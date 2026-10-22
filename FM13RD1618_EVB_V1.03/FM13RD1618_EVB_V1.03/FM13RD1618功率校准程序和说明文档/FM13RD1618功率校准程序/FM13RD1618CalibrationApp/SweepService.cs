using Newtonsoft.Json.Linq;
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Text;
using System.Threading;

namespace FM13RD1618CalibrationApp
{
    /// <summary>
    /// 功率遍历服务（仿 FM446 SweepEngine）：
    /// · 系统遍历 4 个功率寄存器组合（SCDAC×LPF×RES×FIR），每点按校准时序实测输出功率
    ///   （写寄存器 46→45→44→D44 只改控制位 → 开场 → 等待 → 测量(含线损补偿) → 关场）；
    /// · 功率上下限过滤（独立启用开关，数值可为真实 0dBm）：
    ///   – 上限：组合首个 FIR 码（=组合最低功率点）实测 > 上限 → 整组跳过；中途实测 > 上限 → 截断该组剩余码
    ///   – 下限：首码 < 下限 → 按 FIR 名义斜率搜入界码（≤2 次试探 + 最大码终审），
    ///     最大码仍 < 下限才整组跳过（保留"低端越界、高端在界内"的骑跨组合）；入界前的深冷码不测量
    /// · 结果逐点追加 CSV 日志（journal），跳过/入界决定以 ; SKIP/; ENTRY 注释行持久化——
    ///   中断后重新「开始遍历」自动跳过已测点与已判定组合（断点续测）；
    /// · CSV 同时是功率校准参考表：程序启动自动加载；表驱动校准通过 CurrentTable 查询。
    /// </summary>
    public class SweepService : IDisposable
    {
        /* ---------------- 遍历参数（ini [Sweep]） ---------------- */
        public class SweepParams
        {
            public double FreqMhz = 915.25;
            public int FirMin = 0x34;       // 数字增益 TX_FIR(0x0D44) 扫描范围/步进（与校准孔径 0x44±K 匹配）
            public int FirMax = 0x54;
            public int FirStep = 2;
            public List<int> Scdac = new List<int> { 0, 1, 2, 3 };    // 留空=全范围
            public List<int> Lpf = new List<int> { 0, 1, 2, 3 };
            public List<int> Res = new List<int> { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };
            public int MeasureCnt = 1;      // 每点测量次数(取中值)
            public int SettleMs = 100;      // 开场(设定寄存器)后到读取功率值的延时，等场稳定/功率计就绪
            public int IntervalMs = 100;    // 点间冷却
            // 功率上下限（含线损补偿口径；启用与否由独立开关控制，数值本身可为 0）
            public bool PwrHighEnable = false;
            public double PwrHigh = 33;
            public bool PwrLowEnable = false;
            public double PwrLow = 15;

            public int TotalPoints =>
                Math.Max(0, Scdac.Count) * Math.Max(0, Lpf.Count) * Math.Max(0, Res.Count) * FirCodes().Count;

            public List<int> FirCodes()
            {
                var list = new List<int>();
                int step = Math.Max(1, FirStep);
                for (int f = Math.Min(FirMin, FirMax); f <= Math.Max(FirMin, FirMax); f += step) list.Add(f);
                return list;
            }

            public static SweepParams FromIni(AppSettings st, double defaultFreqMhz)
            {
                var p = new SweepParams();
                p.FreqMhz = ParseD(st.Get("Sweep", "FreqMHz", ""), defaultFreqMhz);
                p.FirMin = (int)ParseHex(st.Get("Sweep", "FirMin", "0x34"), 0x34);
                p.FirMax = (int)ParseHex(st.Get("Sweep", "FirMax", "0x54"), 0x54);
                p.FirStep = (int)ParseHex(st.Get("Sweep", "FirStep", "2"), 2);
                if (p.FirStep < 1) p.FirStep = 1;
                p.Scdac = ParseList(st.Get("Sweep", "ScdacList", ""), 0, 3, new List<int> { 0, 1, 2, 3 });
                p.Lpf = ParseList(st.Get("Sweep", "LpfList", ""), 0, 3, new List<int> { 0, 1, 2, 3 });
                p.Res = ParseList(st.Get("Sweep", "ResList", ""), 0, 15, Enumerable.Range(0, 16).ToList());
                p.MeasureCnt = Math.Max(1, (int)ParseHex(st.Get("Sweep", "MeasureCnt", "1"), 1));
                // 开场→读数延时：[Sweep] SettleMs 优先；未配置时沿用 [Calibration] CwSettleMs（行为兼容）
                if (int.TryParse(st.Get("Sweep", "SettleMs", "").Trim(), out int sm) && sm >= 0) p.SettleMs = sm;
                else if (int.TryParse(st.Get("Calibration", "CwSettleMs", "100").Trim(), out int cm) && cm >= 0) p.SettleMs = cm;
                p.IntervalMs = (int)ParseHex(st.Get("Sweep", "IntervalMs", "100"), 100);
                p.PwrHighEnable = GetBool(st, "PwrHighEnable");
                p.PwrHigh = ParseD(st.Get("Sweep", "PwrHigh", ""), 33);
                p.PwrLowEnable = GetBool(st, "PwrLowEnable");
                p.PwrLow = ParseD(st.Get("Sweep", "PwrLow", ""), 15);
                return p;
            }

            private static bool GetBool(AppSettings st, string key) =>
                AppSettings.ParseBool(st.Get("Sweep", key, "0"), false);

            /// <summary>遍历参数落盘 ini [Sweep]（开始遍历时调用，保持界面参数持久化）</summary>
            public void SaveIni(AppSettings st)
            {
                st.Set("Sweep", "FreqMHz", p2s(FreqMhz));
                st.Set("Sweep", "FirMin", "0x" + FirMin.ToString("X2"));
                st.Set("Sweep", "FirMax", "0x" + FirMax.ToString("X2"));
                st.Set("Sweep", "FirStep", FirStep.ToString());
                st.Set("Sweep", "ScdacList", Scdac.Count == 4 && Scdac.SequenceEqual(new[] { 0, 1, 2, 3 }) ? "" : string.Join(",", Scdac));
                st.Set("Sweep", "LpfList", Lpf.Count == 4 && Lpf.SequenceEqual(new[] { 0, 1, 2, 3 }) ? "" : string.Join(",", Lpf));
                st.Set("Sweep", "ResList", Res.Count == 16 && Res.SequenceEqual(Enumerable.Range(0, 16)) ? "" : string.Join(",", Res));
                st.Set("Sweep", "MeasureCnt", MeasureCnt.ToString());
                st.Set("Sweep", "SettleMs", SettleMs.ToString());
                st.Set("Sweep", "IntervalMs", IntervalMs.ToString());
                st.Set("Sweep", "PwrHighEnable", PwrHighEnable ? "1" : "0");
                st.Set("Sweep", "PwrHigh", p2s(PwrHigh));
                st.Set("Sweep", "PwrLowEnable", PwrLowEnable ? "1" : "0");
                st.Set("Sweep", "PwrLow", p2s(PwrLow));
                st.Save();
            }

            public JObject ToJson() => new JObject
            {
                ["freqMhz"] = FreqMhz,
                ["firMin"] = FirMin, ["firMax"] = FirMax, ["firStep"] = FirStep,
                ["scdacList"] = string.Join(",", Scdac), ["lpfList"] = string.Join(",", Lpf), ["resList"] = string.Join(",", Res),
                ["measureCnt"] = MeasureCnt, ["settleMs"] = SettleMs, ["intervalMs"] = IntervalMs,
                ["pwrHighEnable"] = PwrHighEnable, ["pwrHigh"] = PwrHigh,
                ["pwrLowEnable"] = PwrLowEnable, ["pwrLow"] = PwrLow,
                ["totalPoints"] = TotalPoints
            };

            private static string p2s(double v) => v.ToString("0.###", CultureInfo.InvariantCulture);
        }

        /* ---------------- 字段 ---------------- */
        private readonly SimulationService _sim;
        private readonly EventLog _log;
        private readonly AppSettings _settings;
        private readonly object _lock = new object();

        private SweepTable _table = new SweepTable();           // 当前参考表（启动加载/导入/遍历后刷新）
        private HashSet<string> _doneKeys = new HashSet<string>();       // 断点续测: 已完成点 (freq,s,l,r,f)
        private HashSet<string> _skipCombos = new HashSet<string>();     // 断点续测: 已判定整组跳过的组合 (freq,s,l,r)
        private Dictionary<string, int> _entryCodes = new Dictionary<string, int>();  // 断点续测: 冷组合入界码 (freq,s,l,r)→FIR 码
        private bool _running, _paused;
        private CancellationTokenSource _cts;
        private readonly ManualResetEventSlim _pauseGate = new ManualResetEventSlim(true);
        private int _done, _total, _skippedHigh, _skippedCold;
        private string _current = "";
        private DateTime _startTime;
        private SweepTable.Row? _lastRow;
        private string _lastError = "";

        public bool Running => _running;
        public string TablePath => ResolvePath(_settings);
        public int Points { get { lock (_lock) return _table.Count; } }
        /// <summary>当前参考表（表驱动校准查询入口；LoadTable 后实例刷新，取用方应每次重新取）</summary>
        public SweepTable CurrentTable { get { lock (_lock) return _table; } }

        /* ---------------- 路径与加载 ---------------- */

        /// <summary>遍历参考表路径：ini [Sweep] DataPath，留空 = exe 旁 FM13RD1618SweepTable.csv</summary>
        public static string ResolvePath(AppSettings st)
        {
            string p = st.Get("Sweep", "DataPath", "");
            if (string.IsNullOrWhiteSpace(p))
                p = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "FM13RD1618SweepTable.csv");
            return p;
        }

        public SweepService(SimulationService sim, EventLog log, AppSettings settings)
        {
            _sim = sim; _log = log; _settings = settings;
            LoadTable();   // 程序启动自动加载参考表
        }

        /// <summary>加载 CSV 参考表：数据行进 SweepTable；; SKIP/; ENTRY 注释行解析为续测判定标记。
        /// 读取失败（文件被 Excel/网盘同步等独占锁定）时按空表继续运行，不中断程序启动；
        /// 用户可在「功率遍历」页点「重新加载」重试。</summary>
        public void LoadTable()
        {
            string path = TablePath;
            SweepTable t;
            try { t = SweepTable.Load(path); }
            catch (Exception ex)
            {
                _log.Push("sweep", "-", "-", "功率遍历参考表读取失败（" + ex.Message + "），本次按空表运行，可在「功率遍历」页点「重新加载」重试");
                t = new SweepTable { SourcePath = path };
                t.Build();
            }
            var skipCombos = new HashSet<string>();
            var entryCodes = new Dictionary<string, int>();
            int markers = 0;
            try
            {
                if (File.Exists(path))
                {
                    foreach (var raw in File.ReadAllLines(path))
                    {
                        var line = raw.Trim();
                        // ; SKIP,<freq>,<s>,<l>,<r>,high|cold   整组跳过标记
                        if (line.StartsWith("; SKIP,", StringComparison.Ordinal))
                        {
                            var tk = line.Substring(7).Split(',');
                            if (tk.Length >= 5 && TryComboKey(tk[0], tk[1], tk[2], tk[3], out var ck))
                            { skipCombos.Add(ck); markers++; }
                            continue;
                        }
                        // ; ENTRY,<freq>,<s>,<l>,<r>,0xNN   冷组合入界码标记
                        if (line.StartsWith("; ENTRY,", StringComparison.Ordinal))
                        {
                            var tk = line.Substring(8).Split(',');
                            if (tk.Length >= 6 && TryComboKey(tk[0], tk[1], tk[2], tk[3], out var ck) &&
                                int.TryParse(tk[5].Trim().TrimStart('0', 'x', 'X'), NumberStyles.HexNumber, CultureInfo.InvariantCulture, out int f))
                            { entryCodes[ck] = f; markers++; }
                            continue;
                        }
                    }
                }
            }
            catch { }
            lock (_lock)
            {
                _table = t;
                _doneKeys = new HashSet<string>(t.Rows.Select(Key));
                _skipCombos = skipCombos;
                _entryCodes = entryCodes;
            }
            _log.Push("sweep", "-", "-", t.Count > 0
                ? "功率遍历参考表已加载: " + path + "（" + t.Count + " 点，" + t.FileTime.ToString("yyyy-MM-dd HH:mm") +
                  (markers > 0 ? "，续测标记 " + markers + " 条" : "") + "）"
                : "功率遍历参考表为空（" + path + "），可先执行功率遍历或导入 CSV");
        }

        private static string Key(SweepTable.Row r) =>
            r.Freq.ToString("0.###", CultureInfo.InvariantCulture) + "|" + r.S + "|" + r.L + "|" + r.R + "|" + r.F;

        private static string ComboKey(double freq, int s, int l, int r) =>
            freq.ToString("0.###", CultureInfo.InvariantCulture) + "|" + s + "|" + l + "|" + r;

        /// <summary>标记行组合键解析（频率按 0.### 规格化，与写入格式一致）</summary>
        private static bool TryComboKey(string freqTok, string sTok, string lTok, string rTok, out string key)
        {
            key = null;
            if (!double.TryParse(freqTok.Trim(), NumberStyles.Float, CultureInfo.InvariantCulture, out double f)) return false;
            if (!int.TryParse(sTok.Trim(), out int s) || !int.TryParse(lTok.Trim(), out int l) || !int.TryParse(rTok.Trim(), out int r)) return false;
            key = ComboKey(f, s, l, r);
            return true;
        }

        /* ---------------- 遍历任务 ---------------- */

        /// <summary>开始（或断点续测）功率遍历。fresh=true 时清空 journal 重新遍历。</summary>
        public JObject Start(SweepParams p, bool fresh)
        {
            lock (_lock)
            {
                if (_running) return new JObject { ["ok"] = false, ["error"] = "功率遍历已在运行" };
                if (_sim.SweepBusyByOther) return new JObject { ["ok"] = false, ["error"] = "校准/扫描任务运行中，无法开始功率遍历" };
                if (!p.Scdac.Any() || !p.Lpf.Any() || !p.Res.Any() || p.FirCodes().Count == 0)
                    return new JObject { ["ok"] = false, ["error"] = "遍历范围无效（档位列表或 FIR 范围为空）" };
                if (p.FirMin < 0 || p.FirMax > 0x7F || p.FirMin > p.FirMax)
                    return new JObject { ["ok"] = false, ["error"] = "FIR 扫描范围无效（0x00~0x7F 且 下限≤上限）" };
                if (p.PwrHighEnable && p.PwrLowEnable && p.PwrLow >= p.PwrHigh)
                    return new JObject { ["ok"] = false, ["error"] = "功率下限必须小于功率上限（当前 下限 " + p.PwrLow.ToString("0.#") + " ≥ 上限 " + p.PwrHigh.ToString("0.#") + "）" };
            }

            // journal 初始化：fresh 重写文件（带说明头）；续测模式确保文件存在并载入已完成点
            try
            {
                string path = TablePath;
                var dir = Path.GetDirectoryName(path);
                if (!string.IsNullOrEmpty(dir)) Directory.CreateDirectory(dir);
                if (fresh || !File.Exists(path))
                    File.WriteAllText(path, HeaderLines(p), Encoding.UTF8);
            }
            catch (Exception ex)
            {
                return new JObject { ["ok"] = false, ["error"] = "遍历文件初始化失败: " + ex.Message };
            }
            LoadTable();

            p.SaveIni(_settings);   // 参数持久化到 ini [Sweep]

            _cts = new CancellationTokenSource();
            _pauseGate.Set();
            _running = true; _paused = false;
            _total = p.TotalPoints; _done = 0; _skippedHigh = 0; _skippedCold = 0; _current = "";
            _lastError = ""; _lastRow = null;
            _startTime = DateTime.Now;

            // 断点续测统计（仅用于日志提示；进度由遍历循环对跳过点计数）
            int resumed = 0, resumedSkip = 0;
            lock (_lock)
            {
                string pf = p.FreqMhz.ToString("0.###", CultureInfo.InvariantCulture);
                resumed = _table.Rows.Count(r => r.Freq.ToString("0.###", CultureInfo.InvariantCulture) == pf && InGrid(r, p));
                resumedSkip = _skipCombos.Count(k => k.StartsWith(pf + "|", StringComparison.Ordinal) && InGridKey(k, p));
            }

            var th = new Thread(() => Run(p, _cts.Token)) { IsBackground = true, Name = "SweepRunner" };
            th.Start();
            _log.Push("sweep", "-", "-", "功率遍历开始: " + Describe(p) +
                (p.PwrHighEnable ? "，上限 " + p.PwrHigh.ToString("0.#", CultureInfo.InvariantCulture) + " dBm（首点超限整组跳过/中途超限截断）" : "") +
                (p.PwrLowEnable ? "，下限 " + p.PwrLow.ToString("0.#", CultureInfo.InvariantCulture) + " dBm（冷组搜入界码，最大码仍低才跳过）" : "") +
                (resumed > 0 && !fresh ? "（断点续测，journal 已有 " + resumed + " 点" +
                  (resumedSkip > 0 ? "、已判定跳过 " + resumedSkip + " 组" : "") + "将自动跳过）" : ""));
            return new JObject { ["ok"] = true, ["total"] = _total, ["resumed"] = resumed };
        }

        private static bool InGrid(SweepTable.Row r, SweepParams p) =>
            p.Scdac.Contains(r.S) && p.Lpf.Contains(r.L) && p.Res.Contains(r.R) &&
            p.FirCodes().Contains(r.F);

        private static bool InGridKey(string comboKey, SweepParams p)
        {
            var tk = comboKey.Split('|');   // freq|s|l|r
            if (tk.Length != 4) return false;
            if (!int.TryParse(tk[1], out int s) || !int.TryParse(tk[2], out int l) || !int.TryParse(tk[3], out int r)) return false;
            return p.Scdac.Contains(s) && p.Lpf.Contains(l) && p.Res.Contains(r);
        }

        private static string Describe(SweepParams p) =>
            "SCDAC×" + p.Scdac.Count + " × LPF×" + p.Lpf.Count + " × RES×" + p.Res.Count +
            " × FIR 0x" + Math.Min(p.FirMin, p.FirMax).ToString("X2") + "~0x" + Math.Max(p.FirMin, p.FirMax).ToString("X2") +
            " 步进" + p.FirStep + "（" + p.TotalPoints + " 点）@ " + p.FreqMhz.ToString("0.###", CultureInfo.InvariantCulture) + "MHz";

        private void Run(SweepParams p, CancellationToken ct)
        {
            var firCodes = p.FirCodes();
            int consecutiveFail = 0;
            try
            {
                // ① 锁频 + 回读寄存器基底 + 功率计切频（与校准开场一致；锁频可能复位寄存器，必须先锁频再回读基底）
                if (!_sim.SweepPrepareFreq((int)Math.Round(p.FreqMhz * 1000), p.FreqMhz))
                    throw new OperationCanceledException("锁频失败，功率遍历终止");
                string pf = p.FreqMhz.ToString("0.###", CultureInfo.InvariantCulture);
                int settleMs = p.SettleMs;

                // 测一个点（含完整时序与 journal 记录）：journal 已有该点则直接复用旧值（断点续测）。
                // 返回实测功率；功率计偶发失败返回 NaN（该点不记录、计完成；续测时会重试）。硬错误抛出终止遍历。
                double MeasurePoint(int s, int l, int r, int f)
                {
                    double? prev = TableRowPower(p.FreqMhz, s, l, r, f);
                    if (prev.HasValue) { lock (_lock) _done++; return prev.Value; }
                    _current = "SCDAC=" + s + " LPF=" + l + " RES=" + r + "h FIR=0x" + f.ToString("X2");
                    if (!_sim.SweepWriteCombo((s, l, r, f)))
                        throw new Exception("寄存器写入失败（" + _current + "），功率遍历终止");
                    if (!_sim.SweepSetCW(true))
                        throw new Exception("开场失败（" + _current + "），功率遍历终止");
                    Thread.Sleep(Math.Max(0, settleMs));
                    double power;
                    try
                    {
                        power = MeasureMedian(p.MeasureCnt);
                        consecutiveFail = 0;
                    }
                    catch (Exception ex)
                    {
                        _sim.SweepSetCW(false);
                        if (++consecutiveFail >= 10)
                            throw new Exception("功率计连续 10 点测量失败，功率遍历终止（最后错误: " + ex.Message + "）");
                        _log.Push("sweep", "-", "-", "测量失败跳过（" + _current + "）: " + ex.Message);
                        lock (_lock) _done++;
                        return double.NaN;
                    }
                    _sim.SweepSetCW(false);
                    power = Math.Round(power, 2);
                    var row = new SweepTable.Row { S = s, L = l, R = r, F = f, Power = power, Freq = p.FreqMhz };
                    // 先落 journal 再入内存表：追加失败（文件被占用）时内存不记该点，
                    // 保持内存表与 journal 一致（断点续测语义），该点在下次续测时重测
                    try { File.AppendAllText(TablePath, RowLine(row) + "\r\n", Encoding.UTF8); }
                    catch (Exception ex)
                    {
                        _log.Push("sweep", "-", "-", "journal 追加失败（" + _current + "，该点未入表，续测时将重测）: " + ex.Message);
                        lock (_lock) _done++;
                        Thread.Sleep(Math.Max(0, p.IntervalMs));
                        return power;
                    }
                    lock (_lock)
                    {
                        _table.Rows.Add(row);
                        _table.Build();
                        _doneKeys.Add(Key(row));
                        _done++;
                        _lastRow = row;
                    }
                    Thread.Sleep(Math.Max(0, p.IntervalMs));
                    return power;
                }

                foreach (int s in p.Scdac)
                {
                    foreach (int l in p.Lpf)
                    {
                        foreach (int r in p.Res)
                        {
                            ct.ThrowIfCancellationRequested();
                            _pauseGate.Wait(ct);
                            string ckey = ComboKey(p.FreqMhz, s, l, r);
                            string comboDesc = "SCDAC=" + s + " LPF=" + l + " RES=" + r + "h";

                            // ── 续测标记：上轮已判定整组跳过 → 全组计完成 ──
                            if (_skipCombos.Contains(ckey))
                            {
                                lock (_lock) _done += firCodes.Count;
                                continue;
                            }
                            // ── 续测标记：冷组合已判定入界码 → 入界前深冷码计完成 ──
                            int startIdx = 0;
                            if (_entryCodes.TryGetValue(ckey, out int entryF))
                            {
                                while (startIdx < firCodes.Count && firCodes[startIdx] < entryF) startIdx++;
                                lock (_lock) _done += startIdx;
                            }

                            // ── 首点判定（FIR 升序 ⇒ 首码 = 组合最低功率点）──
                            if (startIdx == 0)
                            {
                                double p0 = MeasurePoint(s, l, r, firCodes[0]);
                                if (!double.IsNaN(p0) && p.PwrHighEnable && p0 > p.PwrHigh)
                                {
                                    // 首点已超上限：FIR 单调 ⇒ 整组曲线只会更高 → 跳过整组（首点实测保留入表）
                                    AppendMarker("; SKIP," + pf + "," + s + "," + l + "," + r + ",high");
                                    lock (_lock)
                                    {
                                        _skipCombos.Add(ckey);
                                        _skippedHigh++;
                                        _done += firCodes.Count - 1;   // 首点已计
                                    }
                                    _log.Push("sweep", "-", "-", comboDesc + " 首点 " + p0.ToString("F1", CultureInfo.InvariantCulture) +
                                        " dBm 超上限 " + p.PwrHigh.ToString("0.#", CultureInfo.InvariantCulture) + " → 整组跳过");
                                    continue;
                                }
                                if (!double.IsNaN(p0) && p.PwrLowEnable && p0 < p.PwrLow)
                                {
                                    // ── 冷入界搜索：名义斜率估算入界码（≤2 次试探 + 最大码终审），保留骑跨组合 ──
                                    int curIdx = 0;
                                    double curP = p0;
                                    int probes = 0;
                                    bool comboSkip = false;
                                    while (true)
                                    {
                                        probes++;
                                        bool forceMax = probes >= 3;
                                        int ti;
                                        if (forceMax) ti = firCodes.Count - 1;
                                        else
                                        {
                                            double slope = SimulationService.FirSlopeDbPerCode(firCodes[curIdx]);
                                            if (slope < 0.005) slope = 0.03;
                                            int adv = (int)Math.Ceiling((p.PwrLow - curP) / slope);
                                            ti = GridIndexAtLeast(firCodes, firCodes[curIdx] + Math.Max(1, adv));
                                            if (ti <= curIdx) ti = curIdx + 1;                       // 必须前进
                                            if (ti >= firCodes.Count) ti = firCodes.Count - 1;       // 钳到最大码
                                        }
                                        lock (_lock) _done += ti - curIdx - 1;   // 跳过的深冷码计完成
                                        double tp = MeasurePoint(s, l, r, firCodes[ti]);
                                        if (double.IsNaN(tp)) { startIdx = ti; break; }   // 测量失败→放弃判定，从该码正常扫
                                        if (tp >= p.PwrLow)
                                        {
                                            AppendMarker("; ENTRY," + pf + "," + s + "," + l + "," + r + ",0x" + firCodes[ti].ToString("X2"));
                                            lock (_lock) _entryCodes[ckey] = firCodes[ti];
                                            _log.Push("sweep", "-", "-", comboDesc + " 冷组入界 FIR=0x" + firCodes[ti].ToString("X2") +
                                                "（实测 " + tp.ToString("F1", CultureInfo.InvariantCulture) + " dBm，入界前深冷码跳过）");
                                            startIdx = ti + 1;
                                            break;
                                        }
                                        if (ti == firCodes.Count - 1)
                                        {
                                            // 最大码终审仍低于下限 → 整组跳过（终审点实测保留入表）
                                            AppendMarker("; SKIP," + pf + "," + s + "," + l + "," + r + ",cold");
                                            lock (_lock)
                                            {
                                                _skipCombos.Add(ckey);
                                                _skippedCold++;
                                                _done += firCodes.Count - 1 - ti;
                                            }
                                            _log.Push("sweep", "-", "-", comboDesc + " 最大码 0x" + firCodes[ti].ToString("X2") + " 实测 " +
                                                tp.ToString("F1", CultureInfo.InvariantCulture) + " dBm 仍低于下限 " +
                                                p.PwrLow.ToString("0.#", CultureInfo.InvariantCulture) + " → 整组跳过");
                                            comboSkip = true;
                                            break;
                                        }
                                        curIdx = ti; curP = tp;   // 仍未入界 → 以实测点精化估算继续
                                    }
                                    if (comboSkip) continue;
                                }
                                if (!double.IsNaN(p0)) startIdx = 1;   // 首码已测 → 主循环从第二码开始（避免重复计数）
                            }

                            // ── 正常升序扫描（含中途上限截断：FIR 单调 ⇒ 超限后剩余码只会更高）──
                            bool trunc = false;
                            for (int i = startIdx; i < firCodes.Count; i++)
                            {
                                ct.ThrowIfCancellationRequested();
                                _pauseGate.Wait(ct);
                                if (trunc) { lock (_lock) _done++; continue; }
                                double pw = MeasurePoint(s, l, r, firCodes[i]);
                                if (!double.IsNaN(pw) && p.PwrHighEnable && pw > p.PwrHigh)
                                {
                                    trunc = true;
                                    _log.Push("sweep", "-", "-", "功率 " + pw.ToString("F1", CultureInfo.InvariantCulture) +
                                        " dBm 超上限 " + p.PwrHigh.ToString("0.#", CultureInfo.InvariantCulture) +
                                        "，截断 " + comboDesc + " 剩余 FIR 码");
                                }
                            }
                        }
                    }
                }
                _log.Push("sweep", "-", "-", "功率遍历完成，共 " + _done + "/" + _total + " 点" +
                    (_skippedHigh + _skippedCold > 0 ? "（跳过组合：超上限 " + _skippedHigh + " / 低于下限 " + _skippedCold + "）" : "") +
                    " → " + TablePath);
            }
            catch (OperationCanceledException)
            {
                _lastError = "用户停止（已测数据保留在 journal，可续测）";
                _log.Push("sweep", "-", "-", "功率遍历已停止: " + _lastError);
            }
            catch (Exception ex)
            {
                _lastError = ex.Message;
                _log.Push("sweep", "-", "-", "功率遍历异常终止: " + ex.Message);
            }
            finally
            {
                try { _sim.SweepSetCW(false); } catch { }
                lock (_lock) { _running = false; _paused = false; }
            }
        }

        /// <summary>网格中第一个 ≥ v 的码下标；无则 Count</summary>
        private static int GridIndexAtLeast(List<int> codes, int v)
        {
            for (int i = 0; i < codes.Count; i++) if (codes[i] >= v) return i;
            return codes.Count;
        }

        /// <summary>参考表中既有实测值（本轮 journal 行；断点续测/冷搜索复用）</summary>
        private double? TableRowPower(double freq, int s, int l, int r, int f)
        {
            lock (_lock)
            {
                foreach (var row in _table.Rows)
                    if (row.S == s && row.L == l && row.R == r && row.F == f && Math.Abs(row.Freq - freq) < 0.001)
                        return row.Power;
                return null;
            }
        }

        /// <summary>跳过/入界标记写入 journal（; 开头注释行，数据解析自动忽略，续测逻辑识别）</summary>
        private void AppendMarker(string line)
        {
            try { File.AppendAllText(TablePath, line + "\r\n", Encoding.UTF8); }
            catch (Exception ex) { _log.Push("sweep", "-", "-", "标记写入失败: " + ex.Message); }
        }

        /// <summary>每点测量：N 次取中值（MeasureCnt=1 即单次），走 MeasureOnce（含线损补偿）</summary>
        private double MeasureMedian(int cnt)
        {
            if (cnt <= 1) return _sim.SweepMeasure();
            var list = new List<double>();
            for (int i = 0; i < cnt; i++) list.Add(_sim.SweepMeasure());
            list.Sort();
            return list[list.Count / 2];
        }

        public void Stop() { try { _cts?.Cancel(); } catch { } }
        public void Pause() { if (_running) { _pauseGate.Reset(); _paused = true; _log.Push("sweep", "-", "-", "功率遍历已暂停"); } }
        public void Resume() { if (_running) { _pauseGate.Set(); _paused = false; _log.Push("sweep", "-", "-", "功率遍历已继续"); } }

        /* ---------------- 状态 / 数据 ---------------- */

        public JObject Status()
        {
            lock (_lock)
            {
                double etaSec = 0;
                if (_running && _done > 0)
                    etaSec = (DateTime.Now - _startTime).TotalSeconds / _done * Math.Max(0, _total - _done);
                return new JObject
                {
                    ["running"] = _running,
                    ["paused"] = _paused,
                    ["done"] = _done,
                    ["total"] = _total,
                    ["pct"] = _total > 0 ? Math.Round(_done * 100.0 / _total, 1) : 0,
                    ["etaSec"] = Math.Round(etaSec),
                    ["current"] = _current,
                    ["lastError"] = _lastError,
                    ["lastRow"] = _lastRow.HasValue ? RowJson(_lastRow.Value) : null,
                    ["skippedHigh"] = _skippedHigh,
                    ["skippedCold"] = _skippedCold,
                    ["table"] = new JObject
                    {
                        ["path"] = TablePath,
                        ["points"] = _table.Count,
                        ["loaded"] = true
                    },
                    ["params"] = SweepParams.FromIni(_settings, DefaultFreq()).ToJson()
                };
            }
        }

        public JArray PointsJson()
        {
            lock (_lock) return JArray.FromObject(_table.Rows.Select(RowJson).ToList());
        }

        private static JObject RowJson(SweepTable.Row r) => new JObject
        {
            ["s"] = r.S, ["l"] = r.L, ["r"] = r.R, ["f"] = r.F,
            ["power"] = r.Power, ["freq"] = r.Freq
        };

        private double DefaultFreq()
        {
            try
            {
                var fp = _settings.Get("Calibration", "FreqPoints", "");
                var first = fp.Split(';').FirstOrDefault();
                if (double.TryParse(first, NumberStyles.Float, CultureInfo.InvariantCulture, out var f)) return f;
            }
            catch { }
            return 915.25;
        }

        /* ---------------- 导入 / 导出 ---------------- */

        /// <summary>导入用户提供的遍历 CSV（覆盖写入 DataPath 并重新加载）。返回统计。
        /// 导入内容不含 ; SKIP/; ENTRY 标记时，续测将对各组合重新评估（正常行为）。</summary>
        public JObject ImportCsv(string content)
        {
            if (string.IsNullOrWhiteSpace(content))
                return new JObject { ["ok"] = false, ["error"] = "文件内容为空" };
            var rows = new List<SweepTable.Row>();
            var bad = 0;
            foreach (var line in content.Split('\n'))
            {
                var t = line.TrimEnd('\r').Trim();
                if (t.StartsWith(";", StringComparison.Ordinal) || t.StartsWith("#", StringComparison.Ordinal)) continue;
                if (t.StartsWith("SCDAC,", StringComparison.OrdinalIgnoreCase)) continue;   // 列名行
                var row = SweepTable.ParseLine(line.TrimEnd('\r'));
                if (row.HasValue) rows.Add(row.Value);
                else if (!string.IsNullOrWhiteSpace(t)) bad++;
            }
            if (rows.Count == 0)
                return new JObject { ["ok"] = false, ["error"] = "未解析到有效数据行（须为 SCDAC,LPF,RES,FIR,PowerDbm[,FreqMHz] 格式）" };
            try
            {
                File.WriteAllText(TablePath, HeaderLines(null) + string.Join("\r\n", rows.Select(RowLine)) + "\r\n", Encoding.UTF8);
            }
            catch (Exception ex)
            {
                return new JObject { ["ok"] = false, ["error"] = "写入失败: " + ex.Message };
            }
            LoadTable();
            _log.Push("sweep", "-", "-", "功率遍历参考表已导入: " + TablePath + "（" + rows.Count + " 点，忽略 " + bad + " 无效行）");
            return new JObject { ["ok"] = true, ["points"] = rows.Count, ["skipped"] = bad, ["path"] = TablePath };
        }

        /// <summary>导出标准参考表 CSV（按频率+组合+FIR 排序，带说明头；不含跳过标记——导出件仅承载数据）</summary>
        public string ExportCsv()
        {
            List<SweepTable.Row> rows;
            lock (_lock) rows = _table.Rows.ToList();
            var sb = new StringBuilder();
            sb.Append(HeaderLines(null));
            foreach (var r in rows.OrderBy(x => x.Freq).ThenBy(x => x.S).ThenBy(x => x.L).ThenBy(x => x.R).ThenBy(x => x.F))
                sb.Append(RowLine(r)).Append("\r\n");
            return sb.ToString();
        }

        private static string RowLine(SweepTable.Row r) =>
            r.S + "," + r.L + "," + r.R + ",0x" + r.F.ToString("X2") + "," +
            r.Power.ToString("0.##", CultureInfo.InvariantCulture) + "," +
            r.Freq.ToString("0.###", CultureInfo.InvariantCulture);

        /// <summary>CSV 说明头（注释行 + 列名）：说明列含义/生成方式/断点续测用法</summary>
        private static string HeaderLines(SweepParams p)
        {
            var sb = new StringBuilder();
            sb.AppendLine("; FM13RD1618 功率遍历参考表 v1（功率校准查找表）");
            sb.AppendLine("; 列: SCDAC(0x0C44 bit[9:8] 档位 0~3), LPF(0x0C45 bit[5:4] 档位 0~3), RES(0x0C46 bit[7:4] 档位 0~15),");
            sb.AppendLine(";     FIR(0x0D44 bit[6:0] 数字增益码 0x00~0x7F), PowerDbm(实测输出功率,已含线损补偿), FreqMHz(遍历频率)");
            sb.AppendLine("; 用法: 遍历中断后重新开始自动跳过已测点续测; 表驱动校准按目标功率从本表选模拟组合、");
            sb.AppendLine(";       由 FIR 局部实测斜率夹逼插值精调; 本文件可直接导入(功率遍历→导入CSV), ; 开头说明行自动忽略");
            sb.AppendLine("; 跳过标记(; SKIP,/; ENTRY, 开头)为遍历过程的组合判定记录，续测时自动识别，导入外部数据可删除");
            sb.AppendLine("; 生成: " + DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss") +
                (p != null ? "  遍历参数: " + Describe(p) : ""));
            sb.Append("SCDAC,LPF,RES,FIR,PowerDbm,FreqMHz\r\n");
            return sb.ToString();
        }

        /* ---------------- 校准查询 API（表驱动校准通过 CurrentTable 直接查询） ---------------- */

        /// <summary>目标功率 → 最近行（诊断/外部用）</summary>
        public SweepTable.Row? FindNearest(double targetDbm, double freqMhz = 0) => CurrentTable.FindNearest(targetDbm, freqMhz);

        public void Dispose()
        {
            try { _cts?.Cancel(); } catch { }
            try { _sim.SweepSetCW(false); } catch { }
        }

        private static double ParseD(string s, double def) =>
            double.TryParse(s, NumberStyles.Float, CultureInfo.InvariantCulture, out var v) ? v : def;

        private static long ParseHex(string s, long def)
        {
            if (string.IsNullOrWhiteSpace(s)) return def;
            s = s.Trim();
            return s.StartsWith("0x", StringComparison.OrdinalIgnoreCase)
                ? Convert.ToInt64(s.Substring(2), 16) : long.Parse(s, CultureInfo.InvariantCulture);
        }

        /// <summary>档位列表解析："2,3" → [2,3]；空/非法 → 全档默认值</summary>
        private static List<int> ParseList(string s, int min, int max, List<int> def)
        {
            if (string.IsNullOrWhiteSpace(s)) return new List<int>(def);
            var list = new List<int>();
            foreach (var t in s.Split(',', ';'))
            {
                if (int.TryParse(t.Trim(), out int v) && v >= min && v <= max && !list.Contains(v)) list.Add(v);
            }
            return list.Count > 0 ? list : new List<int>(def);
        }
    }
}
