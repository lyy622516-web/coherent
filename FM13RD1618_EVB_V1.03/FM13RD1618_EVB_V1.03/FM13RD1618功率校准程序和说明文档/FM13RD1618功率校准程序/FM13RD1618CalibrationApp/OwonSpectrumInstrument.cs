using Ivi.Visa;
using System;
using System.Net;
using System.Net.Sockets;
using System.Text;
using System.Collections.Generic;
using System.Globalization;
using System.Threading;

namespace FM13RD1618CalibrationApp
{
    /// <summary>
    /// OWON（利利普）频谱仪作为功率计（XSA805/810/815/825、NSA 系列——含 NSA1036P）。
    /// 连接方式：USB（VISA）或 LAN 直连（VisaAddress = TCP:IP:端口，默认端口 1015，纯 socket 零驱动依赖）。
    /// 连接成功后按 ini [Meter] 配置逐项设置仪器并回读验证（单位/连续扫描/中心频率/扫宽/RBW/衰减/参考电平/频标），
    /// 每项写入协议日志，让用户明确看到设置成功。
    /// 测量（按编程手册）：频标1 开启 + 连续峰值搜索（CPE，自动跟踪峰值）+ :CALC:MARK1:MAX 单次找峰 →
    /// :CALC:MARK1:Y? 读功率（返回带单位如 "9.8dBm"；频标未激活/无信号返回 ERR——驱动显式识别并重激频标重试），
    /// :CALC:MARK1:X? 校验峰值频率（±0.01MHz）。线损补偿由上层 MeasureOnce 统一叠加。
    /// 可配参数（ini [Meter] / 配置界面）：SASpanHz 扫宽（默认 1MHz）、SARbwHz RBW（0=自动，默认 30kHz）、
    /// SAAttAuto 输入衰减自动（默认开）、SARlevDb 参考电平 dBm（留空=35−线损）。
    /// </summary>
    public class OwonSpectrumInstrument : IInstrument
    {
        private readonly object _lock = new object();
        private readonly EventLog _log;
        private readonly string _model;
        private IMessageBasedSession _sess;
        private Socket _sock;                      // LAN 直连传输（TCP:IP:端口，零 VISA 依赖）
        private readonly byte[] _tcpBuf = new byte[64 * 1024];
        private int _tcpLen;
        private string _resource;
        private double _targetMHz;  // SetFrequency 设定的目标中心频率
        private double _centerMHz;  // 仪器当前已配置的中心频率（变化时才重配）
        private int _tcpRecvMs = 3000;

        public OwonSpectrumInstrument(EventLog log) : this("XSA815", log) { }
        public OwonSpectrumInstrument(string model, EventLog log) { _model = model; _log = log; }

        public bool IsConnected { get { lock (_lock) return _sess != null || (_sock != null && _sock.Connected); } }
        public string DisplayName => _model + " 频谱仪(OWON)";
        public string Address => _resource;

        /* ---- ini [Meter] 读取 ----
           AppSettings 构造函数即整读一次 ini 文件，而 Measure 每点都要读 ViewMode/线损等键：
           测量热路径上每次 new 会造成数千次磁盘读（遍历数千点时拖慢节拍），
           这里缓存实例 + 5 秒过期，兼顾配置页保存后的生效时效 */
        private static AppSettings _cfgCache;
        private static DateTime _cfgAt;
        private static readonly object _cfgLock = new object();
        private static AppSettings Cfg()
        {
            lock (_cfgLock)
            {
                if (_cfgCache == null || (DateTime.UtcNow - _cfgAt).TotalSeconds > 5)
                {
                    _cfgCache = new AppSettings();
                    _cfgAt = DateTime.UtcNow;
                }
                return _cfgCache;
            }
        }
        private static string GetStr(string key, string def)
        {
            try { return Cfg().Get("Meter", key, def); }
            catch { return def; }
        }
        private static double GetD(string key, double def)
        {
            try
            {
                return double.TryParse(Cfg().Get("Meter", key), NumberStyles.Float, CultureInfo.InvariantCulture, out var v) ? v : def;
            }
            catch { return def; }
        }
        private static double LineLossDb() => GetD("LineLoss", 30.0);
        /// <summary>ini [Meter] 布尔项（宽松解析 1/0、true/false）</summary>
        private static bool GetBool(string key, bool def)
        {
            try { return AppSettings.ParseBool(GetStr(key, def ? "1" : "0"), def); }
            catch { return def; }
        }
        /// <summary>[Meter] ViewMode（默认开）：读取 Marker 峰值前把迹线切到 VIEW 冻结数据，
        /// 读完切回 WRIT 继续刷新——保证读数期间频谱仪数据保持、读数稳定。</summary>
        private static bool ViewModeEnabled() => GetBool("ViewMode", true);

        /// <summary>LAN 直连地址：形如 TCP:192.168.40.86:1015（不走 VISA，适合 VISA 环境异常的工装）</summary>
        public static bool IsTcpAddr(string address) =>
            !string.IsNullOrWhiteSpace(address) && address.TrimStart().StartsWith("TCP:", StringComparison.OrdinalIgnoreCase);

        public List<string> Discover()
        {
            var result = new List<string>();
            // LAN 直连模式：发现列表即当前配置的 TCP 地址（无需枚举）
            try
            {
                var cfg = Cfg().Get("Meter", "VisaAddress", "");
                if (IsTcpAddr(cfg))
                {
                    result.Add(cfg);
                    _log.Push("meter", "-", "-", "LAN 直连模式: " + cfg + "（不经过 VISA）");
                    return result;
                }
            }
            catch { }
            IEnumerable<string> addrs;
            try { addrs = GlobalResourceManager.Find(); }
            catch (Exception ex)
            {
                _log.Push("meter", "-", "-", "VISA 枚举失败: " + ex.Message);
                return result;
            }
            foreach (var addr in addrs)
            {
                try
                {
                    using (var s = (IMessageBasedSession)GlobalResourceManager.Open(addr))
                    {
                        s.TimeoutMilliseconds = 1500;
                        s.RawIO.Write("*IDN?\n");
                        string idn = (s.RawIO.ReadString() ?? "").Trim();
                        if (IsOwonIdn(idn))
                        {
                            result.Add(addr);
                            _log.Push("meter", "-", "-", "发现频谱仪: " + addr + "  (" + idn + ")");
                        }
                    }
                }
                catch { /* 非 OWON 设备或不可达 */ }
            }
            return result;
        }

        public bool Connect(string address)
        {
            lock (_lock)
            {
                try
                {
                    Disconnect();
                    if (IsTcpAddr(address)) return ConnectTcp(address);
                    var sess = (IMessageBasedSession)GlobalResourceManager.Open(address);
                    sess.TimeoutMilliseconds = 3000;
                    _sess = sess; _resource = address; _centerMHz = 0;
                    string idn = Scpi("*IDN?");
                    if (string.IsNullOrEmpty(idn) || !IsOwonIdn(idn))
                        throw new InstrumentException("设备非 OWON/利利普频谱仪（IDN: " + (idn ?? "无响应") + "）");
                    _log.Push("meter", "-", "-", _model + " 已连接: " + address + "  (" + idn.Trim() + ")");
                    ApplyInstrumentConfig();   // 连接成功即按 ini 配置仪器（逐项回读验证+日志）
                    return true;
                }
                catch (Exception ex)
                {
                    try { _sess?.Dispose(); } catch { }
                    _sess = null;
                    _log.Push("meter", "-", "-", _model + " 连接失败（" + address + "）: " + ex.Message);
                    return false;
                }
            }
        }

        public void Disconnect()
        {
            lock (_lock)
            {
                try { _sess?.Dispose(); } catch { }
                _sess = null;
                try { _sock?.Shutdown(SocketShutdown.Both); } catch { }
                try { _sock?.Close(); } catch { }
                _sock = null;
                _tcpLen = 0;
            }
        }

        /// <summary>LAN 直连（TCP:IP:端口）：纯 socket，不依赖任何 VISA/驱动环境。默认端口 1015</summary>
        private bool ConnectTcp(string address)
        {
            try
            {
                var body = address.Trim().Substring(4);   // 去 "TCP:"
                int port = 1015;                            // OWON/利利普频谱仪 LAN SCPI 端口（NSA1036P 实测）
                var ipPart = body;
                int ci = body.LastIndexOf(':');
                if (ci > 0)
                {
                    ipPart = body.Substring(0, ci);
                    if (!int.TryParse(body.Substring(ci + 1).Trim(), out port) || port <= 0) port = 1015;
                }
                var sock = new Socket(AddressFamily.InterNetwork, SocketType.Stream, ProtocolType.Tcp)
                {
                    ReceiveTimeout = _tcpRecvMs, SendTimeout = 3000, NoDelay = true
                };
                sock.Connect(ipPart.Trim(), port);
                _sock = sock; _resource = address; _centerMHz = 0; _tcpLen = 0;
                string idn = Scpi("*IDN?");
                if (string.IsNullOrEmpty(idn) || !IsOwonIdn(idn))
                    throw new InstrumentException("LAN 设备非 OWON/利利普频谱仪（IDN: " + (idn ?? "无响应") + "）");
                _log.Push("meter", "-", "-", _model + " 已通过 LAN 直连: " + ipPart.Trim() + ":" + port + "  (" + idn.Trim() + ")");
                ApplyInstrumentConfig();   // 连接成功即按 ini 配置仪器（逐项回读验证+日志）
                return true;
            }
            catch (Exception ex)
            {
                try { _sock?.Close(); } catch { }
                _sock = null;
                _log.Push("meter", "-", "-", _model + " LAN 直连失败（" + address + "）: " + ex.Message);
                return false;
            }
        }

        /* ---------------- 仪器配置（连接后/换频后）：逐项设置 + 回读验证 + 日志 ---------------- */

        /// <summary>设置并回读验证。返回回读原始字符串；不符时记警告日志（不中断遍历/校准流程）。</summary>
        private string SetCheck(string setCmd, string queryCmd, string desc, Func<string, bool> ok)
        {
            Scpi(setCmd);
            string got = "";
            try { got = (Scpi(queryCmd) ?? "").Trim(); } catch (Exception ex) { got = "回读失败: " + ex.Message; }
            bool pass;
            try { pass = ok != null ? ok(got) : got.Length > 0; } catch { pass = false; }
            _log.Push("meter", "-", "-", pass
                ? _model + " 设置成功: " + desc + " → " + setCmd + "（回读 " + got + "）"
                : _model + " 设置警告: " + desc + " 回读为 \"" + got + "\"（命令 " + setCmd + "）");
            return got;
        }

        /// <summary>连接成功后/换频后按 ini [Meter] 配置仪器：单位、连续扫描、中心频率、扫宽、RBW、衰减、
        /// 参考电平、频标1（开启+连续峰值+常态模式+找峰）。逐项回读验证并写日志。</summary>
        private void ApplyInstrumentConfig()
        {
            try
            {
                FlushRx();   // 冲刷任何历史残留应答（部分固件对设置命令会回行）
                var sum = new List<string>();

                // ① 功率单位 dBm
                SetCheck(":UNIT:POW DBM", ":UNIT:POW?", "功率单位 dBm", r => r.ToUpperInvariant().Contains("DB"));

                // ② 连续扫描（保证迹线/频标数据持续刷新）
                SetCheck(":INIT:CONT ON", ":INIT:CONT?", "连续扫描", r => r.Trim() == "1" || r.ToUpperInvariant().StartsWith("ON"));

                // ③ 中心频率（校准锁频已设定时）
                if (_targetMHz > 0)
                {
                    double tHz = _targetMHz * 1e6;
                    SetCheck(":FREQ:CENT " + tHz.ToString("0", CultureInfo.InvariantCulture), ":FREQ:CENT?",
                        "中心频率 " + _targetMHz.ToString("0.####", CultureInfo.InvariantCulture) + " MHz",
                        r => { double g = ParseNum(r); return !double.IsNaN(g) && Math.Abs(g - tHz) <= Math.Max(1000, tHz * 1e-6); });
                    sum.Add("中心 " + _targetMHz.ToString("0.####", CultureInfo.InvariantCulture) + "MHz");
                }

                // ④ 扫宽
                double spanHz = GetD("SASpanHz", 1000000);
                if (spanHz > 0)
                {
                    SetCheck(":FREQ:SPAN " + spanHz.ToString("0.##", CultureInfo.InvariantCulture), ":FREQ:SPAN?",
                        "扫宽 " + spanHz.ToString("0.#", CultureInfo.InvariantCulture) + " Hz",
                        r => { double g = ParseNum(r); return !double.IsNaN(g) && Math.Abs(g - spanHz) <= spanHz * 0.02; });
                    sum.Add("扫宽 " + spanHz.ToString("0.#", CultureInfo.InvariantCulture) + "Hz");
                }

                // ⑤ RBW（0=自动）
                double rbwHz = GetD("SARbwHz", 30000);
                if (rbwHz > 0)
                {
                    SetCheck(":BAND:RES:AUTO OFF", ":BAND:RES:AUTO?", "RBW 手动", r => r.Trim() == "0" || r.ToUpperInvariant().StartsWith("OFF"));
                    SetCheck(":BAND:RES " + rbwHz.ToString("0.##", CultureInfo.InvariantCulture), ":BAND:RES?",
                        "RBW " + rbwHz.ToString("0.#", CultureInfo.InvariantCulture) + " Hz",
                        r => { double g = ParseNum(r); return !double.IsNaN(g) && Math.Abs(g - rbwHz) <= rbwHz * 0.05; });
                    sum.Add("RBW " + rbwHz.ToString("0.#", CultureInfo.InvariantCulture) + "Hz");
                }
                else
                {
                    SetCheck(":BAND:RES:AUTO ON", ":BAND:RES:AUTO?", "RBW 自动", r => r.Trim() == "1" || r.ToUpperInvariant().StartsWith("ON"));
                    sum.Add("RBW 自动");
                }

                // ⑥ 输入衰减（自动/手动）
                bool attAuto = !string.Equals(GetStr("SAAttAuto", "1").Trim(), "0", StringComparison.OrdinalIgnoreCase);
                SetCheck(":POW:ATT:AUTO " + (attAuto ? "ON" : "OFF"), ":POW:ATT:AUTO?",
                    "衰减" + (attAuto ? "自动" : "手动"),
                    r => attAuto ? (r.Trim() == "1" || r.ToUpperInvariant().StartsWith("ON"))
                                : (r.Trim() == "0" || r.ToUpperInvariant().StartsWith("OFF")));
                sum.Add(attAuto ? "衰减自动" : "衰减手动");

                // ⑦ 参考电平（留空=35−线损）
                double rlevDb;
                string rlevRaw = GetStr("SARlevDb", "").Trim();
                if (double.TryParse(rlevRaw, NumberStyles.Float, CultureInfo.InvariantCulture, out var rl) && rlevRaw.Length > 0)
                    rlevDb = rl;
                else
                    rlevDb = 35.0 - LineLossDb();
                SetCheck(":DISP:WIN:TRAC:Y:RLEV " + rlevDb.ToString("0.##", CultureInfo.InvariantCulture), ":DISP:WIN:TRAC:Y:RLEV?",
                    "参考电平 " + rlevDb.ToString("0.#", CultureInfo.InvariantCulture) + " dBm",
                    r => { double g = ParseNum(r); return !double.IsNaN(g) && Math.Abs(g - rlevDb) <= 0.6; });
                sum.Add("参考电平 " + rlevDb.ToString("0.#", CultureInfo.InvariantCulture) + "dBm");

                // ⑦b 幅度刻度/格（ini [Meter] SaScaleDb，默认 5dB，0=不下发保持仪器现状）
                // 指令 :DISPlay:WINdow:TRACe:Y[:SCALe]:PDIVision——NSA1036P 与 Keysight X 系列同语法树
                double scaleDb = GetD("SaScaleDb", 5);
                if (scaleDb > 0)
                {
                    SetCheck(":DISP:WIN:TRAC:Y:PDIV " + scaleDb.ToString("0.##", CultureInfo.InvariantCulture), ":DISP:WIN:TRAC:Y:PDIV?",
                        "幅度刻度/格 " + scaleDb.ToString("0.##", CultureInfo.InvariantCulture) + " dB",
                        r => { double g = ParseNum(r); return !double.IsNaN(g) && Math.Abs(g - scaleDb) <= 0.05; });
                    sum.Add("刻度 " + scaleDb.ToString("0.##", CultureInfo.InvariantCulture) + "dB/格");
                }

                // ⑧ 频标1：开启 → 连续峰值（自动跟踪）→ 常态模式 → 找峰
                // STAT? 在部分固件（NSA1036P V1.0.7）返回频标模式（如 NORMal）而非 1/0——
                // 验证放宽为"非 0/OFF/ERR 即通过"，避免误报与测量中的重发风暴
                SetCheck(":CALC:MARK1:STAT ON", ":CALC:MARK1:STAT?", "频标1 开启",
                    r => { var u = r.Trim().ToUpperInvariant(); return u != "0" && u != "OFF" && u != "ERR" && u.Length > 0; });
                SetCheck(":CALC:MARK1:CPE ON", ":CALC:MARK1:CPE?", "频标连续峰值搜索（自动跟踪峰值）",
                    r => r.Trim() == "1" || r.Trim().ToUpperInvariant().StartsWith("ON"));
                SetCheck(":CALC:MARK1:MODE NORM", ":CALC:MARK1:MODE?", "频标常态模式", r => r.ToUpperInvariant().Contains("NORM"));
                sum.Add("峰值频标自动跟踪(CPE)");

                // 迹线模式复位为刷新：清掉上次会话可能遗留的 VIEW（避免界面/测量停留在冻结迹线）
                SetCheck(":TRAC1:MODE WRIT", ":TRAC1:MODE?", "迹线模式 刷新(WRIT)",
                    r => { var u = r.Trim().ToUpperInvariant(); return u.StartsWith("WRIT"); });
                sum.Add("迹线" + (ViewModeEnabled() ? "读数冻结(VIEW)" : "常态刷新"));

                _centerMHz = _targetMHz;
                Thread.Sleep(300);  // 等至少一次完整扫描（CPE 才会定位到真实峰值）
                FlushRx();          // 丢弃等待期间可能到来的计划外应答
                _log.Push("meter", "-", "-", _model + " 配置完成：" + string.Join("，", sum) + "，测量时仅查询 X?/Y?");
            }
            catch (Exception ex)
            {
                _log.Push("meter", "-", "-", _model + " 配置过程异常（连接仍保持）: " + ex.Message);
            }
        }

        /// <summary>设置测量频率（Hz）：记录目标中心频率，测量前且变化时才重配仪器</summary>
        public void SetFrequency(double hz)
        {
            lock (_lock) _targetMHz = hz / 1e6;
        }

        /// <summary>仪器配置：仅在中心频率变化时重配（完整逐项配置 + 日志），换频后延时等待扫描完成</summary>
        private void Configure()
        {
            ApplyInstrumentConfig();
            Thread.Sleep(200);  //等一次扫描完成
        }

        /// <summary>功率测量：CPE 连续峰值自动跟踪已就绪，测量时仅查询 X?/Y?（请求/应答一一对应，
        /// 不发任何可能带回行的动作/设置命令，杜绝 TCP 行协议应答错位）。Y? 异常时走恢复流程重试一次。</summary>
        public double Measure()
        {
            lock (_lock)
            {
                if (_sess == null && _sock == null) throw new InstrumentException(_model + " 未连接");
                if (_targetMHz > 0 && (_centerMHz <= 0 || Math.Abs(_centerMHz - _targetMHz) > 0.01)) Configure();

                string lastRaw = "";
                double m = double.NaN, f = double.NaN;
                bool viewMode = ViewModeEnabled();   // [Meter] ViewMode：默认开
                for (int attempt = 0; attempt < 2; attempt++)
                {
                    FlushRx();   // 丢弃任何残留应答，保证接下来两条查询的应答严格对应
                    if (viewMode) SetTraceMode("VIEW");   // 冻结迹线：读数期间保持频谱仪数据不变
                    try
                    {
                        lastRaw = QueryTrim(":CALC:MARK1:Y?");
                        m = ParseNum(lastRaw);
                        if (!double.IsNaN(m)) f = ParseNum(QueryTrim(":CALC:MARK1:X?"));
                    }
                    finally
                    {
                        if (viewMode) SetTraceMode("WRIT");   // 无论成功与否都恢复刷新
                    }
                    if (double.IsNaN(m))
                    {
                        _log.Push("meter", "-", "-", _model + " Y? 返回 \"" + lastRaw + "\"，执行频标恢复后重试");
                        RecoverMarker();   // 重配频标（CPE 自动跟踪）+ 等一次扫描 + 冲刷
                        continue;
                    }
                    break;
                }
                if (double.IsNaN(m))
                {
                    bool err = lastRaw.ToUpperInvariant().StartsWith("ERR");
                    throw new InstrumentException(_model + " 读取峰值功率失败" +
                        (err ? "（仪器返回 ERR：频标未激活或迹线无信号，请确认信号发生与扫描状态）" : "（返回 \"" + lastRaw + "\"）"));
                }

                if (!double.IsNaN(f) && _targetMHz > 0 && ((f < (_targetMHz - 0.01) * 1e6) || (f > (_targetMHz + 0.01) * 1e6)))
                {
                    throw new InstrumentException("峰值频率偏移：应为 " + _targetMHz.ToString("0.###", CultureInfo.InvariantCulture) +
                        "MHz，实际 " + (f / 1e6).ToString("0.###", CultureInfo.InvariantCulture) + "MHz（信号异常或无载波）");
                }
                return m;
            }
        }

        /// <summary>设置迹线模式（手册 :TRACe<n>:MODE {WRITe|MAXHold|MINHold|BLANK|VIEW}）。
        /// VIEW=保持当前迹线内容（冻结），WRIT=刷新。查询形式为 :TRAC1:MODE? </summary>
        private void SetTraceMode(string mode)
        {
            try { Scpi(":TRAC1:MODE " + mode); } catch (Exception ex) { _log.Push("meter", "-", "-", _model + " 迹线模式设置失败(" + mode + "): " + ex.Message); }
        }

        /// <summary>查询并裁剪应答（请求/应答一一对应的唯一测量通道）</summary>
        private string QueryTrim(string query)
        {
            return (Scpi(query) ?? "").Trim();
        }

        /// <summary>频标恢复：重发 STAT ON/CPE ON（吞掉其可能应答）→ 等一次扫描（CPE 重新定位峰值）→ 冲刷</summary>
        private void RecoverMarker()
        {
            try
            {
                FlushRx();
                Scpi(":CALC:MARK1:STAT ON");
                Scpi(":CALC:MARK1:CPE ON");
                Scpi(":UNIT:POW DBM");
                Thread.Sleep(60);   // 给固件时间吐出设置命令的任何应答
                FlushRx();          // 丢弃之——测量查询前缓冲必须干净
                Thread.Sleep(300);  // 等至少一次完整扫描
                FlushRx();
            }
            catch (Exception ex) { _log.Push("meter", "-", "-", _model + " 频标恢复异常: " + ex.Message); }
        }

        /// <summary>冲刷接收缓冲：丢弃一切历史残留应答（部分固件对设置/动作命令会返回计划外行，
        /// 残留会把后续查询的应答顶错位——表现为 Y? 恒读到 0 等错值）</summary>
        private void FlushRx()
        {
            _tcpLen = 0;   // 行缓冲一并丢弃
            try
            {
                if (_sock != null)
                {
                    var t = new byte[4096];
                    while (_sock.Poll(0, SelectMode.SelectRead))
                    {
                        int n = _sock.Receive(t, t.Length, SocketFlags.None);
                        if (n <= 0) break;
                    }
                }
                else _sess?.Clear();   // VISA: viClear 清设备输出缓冲
            }
            catch { }
        }

        /* 通信测试：未连接则自动发现连接，然后 *IDN? 验证 */
        public bool PingTest(out string detail)
        {
            lock (_lock)
            {
                detail = "";
                try
                {
                    if (_sess == null && _sock == null)
                    {
                        var list = Discover();
                        if (list.Count == 0) { detail = "未发现 OWON/利利普频谱仪（VISA 枚举失败；可在 [Meter] VisaAddress 填 TCP:IP:端口 走 LAN 直连）"; return false; }
                        if (!Connect(list[0])) { detail = "连接失败: " + list[0]; return false; }
                    }
                    string idn = Scpi("*IDN?");
                    if (string.IsNullOrWhiteSpace(idn)) { detail = "IDN 查询无返回"; return false; }
                    detail = "通信正常，IDN: " + idn.Trim();
                    return true;
                }
                catch (Exception ex) { detail = "异常: " + ex.Message; return false; }
            }
        }

        public string Info()
        {
            lock (_lock)
            {
                if (_sess == null && _sock == null) return "未连接";
                try
                {
                    string idn = Scpi("*IDN?");
                    return string.IsNullOrWhiteSpace(idn) ? (_resource ?? "已连接") : idn.Trim();
                }
                catch { return _resource ?? "已连接"; }
            }
        }

        /// <summary>利利普设备 IDN 识别：OWON / LILLIPUT 品牌字样，或 XSA、NSA 型号前缀（NSA1xxx 含 NSA1036P）</summary>
        private static bool IsOwonIdn(string idn)
        {
            if (string.IsNullOrWhiteSpace(idn)) return false;
            string u = idn.ToUpperInvariant();
            return u.Contains("OWON") || u.Contains("LILLIPUT") || u.Contains("XSA") ||
                   u.Contains("NSA1") || System.Text.RegularExpressions.Regex.IsMatch(u, @"\bNSA\d");
        }

        private string Scpi(string cmd)
        {
            if (_sock != null) return ScpiTcp(cmd);
            _sess.RawIO.Write(cmd + "\n");
            return cmd.TrimEnd().EndsWith("?") ? _sess.RawIO.ReadString() : null;
        }

        /// <summary>TCP 直连 SCPI：写命令行，查询时按行读回应答（换行结尾，兼容回车）</summary>
        private string ScpiTcp(string cmd)
        {
            var w = Encoding.ASCII.GetBytes(cmd.TrimEnd() + "\n");
            _sock.Send(w);
            if (!cmd.TrimEnd().EndsWith("?")) return null;
            int nl;
            while ((nl = IndexOfLf(_tcpBuf, _tcpLen)) < 0)
            {
                if (_tcpLen >= _tcpBuf.Length) throw new InstrumentException("LAN 读缓冲溢出（无换行结尾）");
                int n = _sock.Receive(_tcpBuf, _tcpLen, _tcpBuf.Length - _tcpLen, SocketFlags.None);
                if (n <= 0) throw new InstrumentException("LAN 连接中断");
                _tcpLen += n;
            }
            string resp = Encoding.ASCII.GetString(_tcpBuf, 0, nl).TrimEnd('\r');
            Buffer.BlockCopy(_tcpBuf, nl + 1, _tcpBuf, 0, _tcpLen - nl - 1);
            _tcpLen -= nl + 1;
            return resp;
        }

        private static int IndexOfLf(byte[] buf, int len)
        {
            for (int i = 0; i < len; i++) if (buf[i] == (byte)'\n') return i;
            return -1;
        }

        /// <summary>后缀容忍数值解析: 取前导数值字符（"9.8dBm"→9.8, "3e+8Hz"→3e8），ERR/N/A/空→NaN</summary>
        private static double ParseNum(string s)
        {
            if (string.IsNullOrWhiteSpace(s)) return double.NaN;
            string t = s.Trim().TrimEnd('\r', '\n');
            int end = 0;
            while (end < t.Length && (char.IsDigit(t[end]) || "+-.eE".IndexOf(t[end]) >= 0)) end++;
            if (end == 0) return double.NaN;
            return double.TryParse(t.Substring(0, end), NumberStyles.Float,
                CultureInfo.InvariantCulture, out double v) ? v : double.NaN;
        }
    }
}
