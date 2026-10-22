using Newtonsoft.Json.Linq;
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Text;

namespace FM13RD1618CalibrationApp
{
    /// <summary>
    /// ini 配置读写 + 默认配置（与前端 config JSON 结构一致）
    /// </summary>
    public class AppSettings
    {
        public const string FileName = "FM13RD1618Calibration.ini";
        public static string WebView2DataDir =>
            Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "FM13RD1618CalibrationApp", "WebView2");

        private readonly Dictionary<string, Dictionary<string, string>> _ini =
            new Dictionary<string, Dictionary<string, string>>(StringComparer.OrdinalIgnoreCase);

        /// <summary>_ini 读写锁：HTTP 线程池并发调 Get（/api/status 轮询）与 Set/Reload（配置保存/导入）
        /// 会对 Dictionary 并发读写——rehash 时可能抛异常或挂死，必须串行化</summary>
        private readonly object _sync = new object();

        /// <summary>原始文件行（含注释/空行/顺序）：保存时作为骨架就地更新键值，保证注释不丢失。
        /// null = 文件不存在（保存时按字典生成裸键值文件）。</summary>
        private List<string> _rawLines;

        public string IniPath { get; }
        public bool IniExists { get; private set; }

        public AppSettings()
        {
            IniPath = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, FileName);
            Reload();
        }

        /// <summary>按默认配置创建 ini 文件并重新加载。返回是否创建成功。
        /// 优先使用内嵌的 FM13RD1618CalibrationTemplate.ini（完整中文注释）作为文件骨架，
        /// 再以代码默认值就地覆盖键值；无内嵌模板时退化为裸键值文件。
        /// 由 UI 在用户确认后调用（不做静默创建，避免掩盖用户自有 ini 放错位置等问题）。</summary>
        public bool EnsureDefaultIni()
        {
            try
            {
                if (IniExists) return true;
                var asm = typeof(AppSettings).Assembly;
                var resName = asm.GetManifestResourceNames()
                    .FirstOrDefault(n => n.EndsWith("FM13RD1618CalibrationTemplate.ini", StringComparison.OrdinalIgnoreCase));
                if (resName != null)
                {
                    using (var rs = asm.GetManifestResourceStream(resName))
                    using (var fs = new FileStream(IniPath, FileMode.Create, FileAccess.Write))
                    {
                        rs?.CopyTo(fs);
                    }
                    Reload();
                    SaveConfig(DefaultConfig());
                    return IniExists;
                }
                SaveConfig(DefaultConfig());
                Reload();
                return IniExists;
            }
            catch { return false; }
        }

        /// <summary>恢复默认配置并落盘 ini（配置页「恢复默认」按钮；返回重载后的配置）</summary>
        public JObject ResetToDefaults()
        {
            SaveConfig(DefaultConfig());
            Reload();
            return LoadConfig();
        }

        public void Reload()
        {
            lock (_sync)
            {
                _ini.Clear();
                _rawLines = null;
                IniExists = false;
                try
                {
                    if (!File.Exists(IniPath)) return;
                    IniExists = true;
                    _rawLines = ReadAllLinesSmart(IniPath).ToList();
                    var lines = _rawLines;
                    string section = "";
                    foreach (var raw in lines)
                    {
                        var line = raw.Trim();
                        if (line.Length == 0 || line.StartsWith(";") || line.StartsWith("#")) continue;
                        if (line.StartsWith("[") && line.EndsWith("]"))
                        {
                            section = line.Substring(1, line.Length - 2).Trim();
                            if (!_ini.ContainsKey(section)) _ini[section] = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
                            continue;
                        }
                        int eq = line.IndexOf('=');
                        if (eq > 0 && section.Length > 0)
                        {
                            var key = line.Substring(0, eq).Trim();
                            var val = line.Substring(eq + 1).Trim();
                            _ini[section][key] = val;
                        }
                    }
                }
                catch { }
            }
        }

        /// <summary>宽松布尔解析：接受 1/0、true/false、yes/no、on/off（大小写不敏感）。
        /// ini 中布尔键既可用 1/0 也可用 true/false（用户手册示例用 true/false），二者等价。</summary>
        public static bool ParseBool(string s, bool def)
        {
            if (string.IsNullOrWhiteSpace(s)) return def;
            switch (s.Trim().ToLowerInvariant())
            {
                case "1": case "true": case "yes": case "on": return true;
                case "0": case "false": case "no": case "off": return false;
                default: return def;
            }
        }

        public string Get(string section, string key, string def = "")
        {
            lock (_sync)
            {
                return _ini.TryGetValue(section, out var sec) && sec.TryGetValue(key, out var v) ? v : def;
            }
        }

        public void Set(string section, string key, string value)
        {
            lock (_sync)
            {
                if (!_ini.TryGetValue(section, out var sec)) _ini[section] = sec = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
                sec[key] = value;
            }
        }

        /// <summary>保存配置：在原文件骨架上就地更新键值——注释行、节顺序、空行完整保留；
        /// 新增键追加到所属节末尾，新增节追加到文件末尾；无原始文件时按字典生成裸键值文件。
        /// 始终以 UTF-8(BOM) 落盘。</summary>
        public void Save()
        {
            lock (_sync)
            {
                try
                {
                    var sb = new StringBuilder();
                    if (_rawLines == null)
                    {
                        foreach (var sec in _ini)
                        {
                            sb.Append("[").Append(sec.Key).AppendLine("]");
                            foreach (var kv in sec.Value) sb.Append(kv.Key).Append("=").AppendLine(kv.Value);
                            sb.AppendLine();
                        }
                    }
                    else
                    {
                        string section = "";
                        var emitted = new HashSet<string>(StringComparer.OrdinalIgnoreCase);   // "节|键" 已就地更新
                        foreach (var raw in _rawLines)
                        {
                            var line = raw.Trim();
                            if (line.StartsWith("[") && line.EndsWith("]"))
                            {
                                section = line.Substring(1, line.Length - 2).Trim();
                                sb.Append(raw).AppendLine();
                                continue;
                            }
                            int eq = line.IndexOf('=');
                            var key = eq > 0 ? line.Substring(0, eq).Trim() : "";
                            if (eq > 0 && section.Length > 0 &&
                                _ini.TryGetValue(section, out var sec) && sec.TryGetValue(key, out var val))
                            {
                                sb.Append(key).Append("=").AppendLine(val);
                                emitted.Add(section + "|" + key);
                            }
                            else
                            {
                                sb.Append(raw).AppendLine();   // 注释/空行原样保留
                            }
                        }
                        // 追加新键（按节分组，保持字典中的节顺序；新节自动带节头）
                        foreach (var secPair in _ini)
                        {
                            if (!secPair.Value.Any(kv => !emitted.Contains(secPair.Key + "|" + kv.Key))) continue;
                            sb.AppendLine();
                            sb.Append("[").Append(secPair.Key).AppendLine("]");
                            foreach (var kv in secPair.Value)
                                if (!emitted.Contains(secPair.Key + "|" + kv.Key))
                                    sb.Append(kv.Key).Append("=").AppendLine(kv.Value);
                        }
                    }
                    File.WriteAllText(IniPath, sb.ToString(), new UTF8Encoding(true));
                    IniExists = true;
                }
                catch { }
            }
        }

        public void MarkIniCreated() => IniExists = true;

        /* ---------------- 默认配置 ---------------- */
        /// <summary>智能读取 ini 行：BOM 检测（UTF-8/UTF-16）+ 无 BOM 时 UTF-8 严格读取，失败回退 GBK（记事本 ANSI 保存兼容）</summary>
        private static string[] ReadAllLinesSmart(string path)
        {
            var raw = File.ReadAllBytes(path);
            // UTF-16 LE/BE BOM
            if (raw.Length >= 2 && raw[0] == 0xFF && raw[1] == 0xFE)
                return File.ReadAllLines(path, Encoding.Unicode);
            if (raw.Length >= 2 && raw[0] == 0xFE && raw[1] == 0xFF)
                return File.ReadAllLines(path, Encoding.BigEndianUnicode);
            // 无 BOM：先严格 UTF-8（键值均为 ASCII 可忽略注释），乱码则回退 GBK
            try
            {
                var strict = new UTF8Encoding(false, true);
                return File.ReadAllLines(path, strict);
            }
            catch (DecoderFallbackException)
            {
                try { return File.ReadAllLines(path, Encoding.GetEncoding(936)); }
                catch { return File.ReadAllLines(path, Encoding.UTF8); }
            }
        }

        public JObject DefaultConfig()
        {
            return new JObject
            {
                ["freqPoints"] = new JArray(915.25, 920.625, 924.375),
                ["pwrMin"] = 0d, ["pwrMax"] = 36d,
                ["pwrStep"] = 1d,   // 功率步进固定 1 dB（整数 dBm 档，与 OEM 档位对齐；ini 已移除 PwrStep 配置）
                ["errMax"] = 0.5, ["errMin"] = -0.5,
                ["powerOffsetDb"] = 0d,   // 基线偏移 K：校准逼近目标 = 功率档位 + K（正=整体上浮，负=整体下降；验证不叠加）
                ["cwSettleMs"] = 100, ["coolDownMs"] = 100, ["maxIterations"] = 6,
                // 表驱动校准算法参数（规格 v1.0）：FIR 窗口夹逼 + 每频点 2 点表锚定 + 分段冷却
                ["firCenter"] = 0x44, ["firRadius"] = 16, ["firFineRounds"] = 3, ["gearTries"] = 4,
                ["anchorEnable"] = true, ["anchorShapeWarnDb"] = 0.5, ["rtCompEnable"] = true,   // 表补偿实时修正：实测残差实时并入锚定偏移，加速下一点查表逼近
                ["highPwrDbm"] = 30.0, ["highPwrFactor"] = 2.0,
                // 寄存器非控制位安全基底（「恢复寄存器基底」用）：默认取本模块实测值，非控制位含功率使能位
                ["restore"] = new JObject { ["c44"] = 0x00000141L, ["c45"] = 0x00000065L, ["c46"] = 0x00000030L, ["d44"] = 0x00000044L },
                // seed 各项统一为 32bit 寄存器原始值（与 SaveAsSeed 落盘格式一致）：SCDAC=0x300(档3) LPF=0x30(档3) RES=0 FIR=0x44
                // freqKhz=保存标定值时的锁频频率（锚点测量频率）；power=种子参考功率（0=未保存，锚点跳过发射校验）
                ["seed"] = new JObject { ["scdac"] = 0x300, ["lpf"] = 0x30, ["res"] = 0x0, ["fir"] = 0x44, ["freqKhz"] = 0, ["power"] = 0d },
                ["seedCheckTolDb"] = 5d, // 锚点实测功率与种子参考功率的最大允许偏差（绝对值 dB）
                ["reader"] = new JObject { ["com"] = "COM14", ["baud"] = 115200 },
                ["meter"] = new JObject { ["enable"] = true, ["type"] = "N1911A", ["visaAddr"] = "USB0::0x0957::0x0D09::MY46525901::0::INSTR", ["lineLoss"] = 20.0, ["saSpan"] = 1000000, ["saRbw"] = 30000, ["saAttAuto"] = true, ["saRlev"] = 4.0, ["saScale"] = 5.0, ["viewMode"] = true },
                // 校准验证流程（[CalibTest]）：校准完成后自动验证，可对失败点重校准；误差标准独立于校准
                // antChannel = 功率指令验证的天线通道（HOST 0x0113，0=通道0）
                ["calibTest"] = new JObject { ["enable"] = true, ["calibAgain"] = false, ["calibCountMax"] = 3,
                                            ["errMin"] = -0.1, ["errMax"] = 0.7, ["resetWaitMs"] = 1500, ["antChannel"] = 0, ["firTuneTolDb"] = 1.5 },
                ["gain"] = new JObject { ["scdac"] = "00:-20,01:-10.5,10:-6.0,11:-3.1", ["lpf"] = "00:-18,01:-12,10:-6,11:0", ["resStepDb"] = 2, ["firDefault"] = "0x44", ["firMin"] = 0x20, ["firMax"] = 0x60 },
                ["oem"] = new JObject { ["saveEnable"] = true, ["baseAddr"] = 0x1076, ["addrStep"] = 4, ["fields"] = "0x0C44,0x0D44,0x0C46,0x0C45" },
                ["simpleMode"] = false,
                // 界面可选项：[UI] ShowScanTab=1 显示「功率扫描」选项卡（默认隐藏）
                ["ui"] = new JObject { ["showScanTab"] = false },
                // 校准提速：[Calibration] SeedTableEnable/SeedTablePath（跨模块种子表）、DeltaRegWrite（增量写寄存器，默认关）
                ["seedTable"] = new JObject { ["enable"] = true, ["path"] = "" },
                ["deltaRegWrite"] = false,
                ["iniExists"] = IniExists,
                ["iniPath"] = IniPath
            };
        }

        /// <summary>最近一次 LoadConfig 发现的配置问题（布尔值拼写错误等），供启动时推入协议日志提醒用户</summary>
        public List<string> LatestConfigWarnings { get; } = new List<string>();

        /// <summary>加载 ini：默认值 + ini 覆盖（标量项）</summary>
        public JObject LoadConfig()
        {
            var c = DefaultConfig();
            LatestConfigWarnings.Clear();
            if (!IniExists) return c;

            double D(string key, double def) { return double.TryParse(Get("Calibration", key), NumberStyles.Float, CultureInfo.InvariantCulture, out var v) ? v : def; }
            int I(string key, int def) { return int.TryParse(Get("Calibration", key), out var v) ? v : def; }
            // 布尔解析（带告警）：非法值（如 true 拼错成 ture）记入警告并按默认处理，避免静默失效
            bool BW(string section, string key, bool def)
            {
                string raw = Get(section, key);
                if (string.IsNullOrWhiteSpace(raw)) return def;
                switch (raw.Trim().ToLowerInvariant())
                {
                    case "1": case "true": case "yes": case "on": return true;
                    case "0": case "false": case "no": case "off": return false;
                    default:
                        LatestConfigWarnings.Add("[" + section + "] " + key + "=" + raw.Trim() +
                            " 无法识别（合法值：0/1/true/false），已按默认 " + (def ? "1" : "0") + " 处理，请修正 ini");
                        return def;
                }
            }

            var fp = Get("Calibration", "FreqPoints");
            if (!string.IsNullOrEmpty(fp))
            {
                var arr = new JArray();
                foreach (var s in fp.Split(';'))
                {
                    if (double.TryParse(s.Trim(), NumberStyles.Float, CultureInfo.InvariantCulture, out var f)) arr.Add(f);
                    else if (s.Trim().Length > 0)
                        LatestConfigWarnings.Add("[Calibration] FreqPoints 含无法解析的频点 \"" + s.Trim() + "\"（已跳过）");
                }
                if (arr.Count > 0) c["freqPoints"] = arr;
            }
            c["pwrMin"] = D("PwrMin", (double)c["pwrMin"]);
            c["pwrMax"] = D("PwrMax", (double)c["pwrMax"]);
            // PwrStep 已移除：功率步进固定 1 dB（整数 dBm 档）；ini 残留的 PwrStep 行不再读取
            c["errMax"] = D("ErrorMax", (double)c["errMax"]);
            c["errMin"] = D("ErrorMin", (double)c["errMin"]);
            c["powerOffsetDb"] = D("PowerOffsetDb", (double)c["powerOffsetDb"]);
            c["cwSettleMs"] = I("CwSettleMs", (int)c["cwSettleMs"]);
            c["coolDownMs"] = I("CoolDownMs", (int)c["coolDownMs"]);
            c["maxIterations"] = I("MaxIterations", (int)c["maxIterations"]);

            // 表驱动校准算法参数（FirCenter 十六进制；其余十进制）
            c["firCenter"] = (int)ParseHex(Get("Calibration", "FirCenter", "0x44"), 0x44);
            c["firRadius"] = I2("Calibration", "FirRadius", (int)c["firRadius"]);
            c["firFineRounds"] = I2("Calibration", "FirFineRounds", (int)c["firFineRounds"]);
            c["gearTries"] = I2("Calibration", "GearTries", (int)c["gearTries"]);
            c["anchorEnable"] = BW("Calibration", "AnchorEnable", true);
            c["rtCompEnable"] = BW("Calibration", "RtCompEnable", true);
            c["anchorShapeWarnDb"] = D2("Calibration", "AnchorShapeWarnDb", (double)c["anchorShapeWarnDb"]);
            c["highPwrDbm"] = D2("Calibration", "HighPwrDbm", (double)c["highPwrDbm"]);
            c["highPwrFactor"] = D2("Calibration", "HighPwrFactor", (double)c["highPwrFactor"]);
            // 寄存器非控制位安全基底（4 个寄存器完整 32bit 十六进制值）
            c["restore"]["c44"] = ParseHex(Get("Calibration", "RestoreC44", "0x00000141"), 0x00000141);
            c["restore"]["c45"] = ParseHex(Get("Calibration", "RestoreC45", "0x00000065"), 0x00000065);
            c["restore"]["c46"] = ParseHex(Get("Calibration", "RestoreC46", "0x00000030"), 0x00000030);
            c["restore"]["d44"] = ParseHex(Get("Calibration", "RestoreD44", "0x00000044"), 0x00000044);

            // 基准种子：必须从 ini 读回，否则校准锚点写入的 SeedSCDAC/LPF/RES/FIR/频率 重载后会被默认值覆盖（数据丢失）。
            // 种子为完整 32bit 寄存器原始值（含非控制位），推荐十六进制（0x……）；兼容旧版十进制写法（无 0x 前缀按十进制解析）
            int seedS = (int)ParseHex(Get("Calibration", "SeedSCDAC", ""), (long)(int)c["seed"]["scdac"]);
            int seedL = (int)ParseHex(Get("Calibration", "SeedLPF", ""), (long)(int)c["seed"]["lpf"]);
            int seedR = (int)ParseHex(Get("Calibration", "SeedRES", ""), (long)(int)c["seed"]["res"]);
            // SeedFIR 始终是十六进制寄存器值（0x00~0x7F）：统一按十六进制解析，兼容 "0x44" 和 "44" 两种写法
            string firStr = Get("Calibration", "SeedFIR", "44");
            firStr = firStr.Trim();
            if (firStr.StartsWith("0x", StringComparison.OrdinalIgnoreCase)) firStr = firStr.Substring(2);
            int seedF = int.TryParse(firStr, NumberStyles.HexNumber, CultureInfo.InvariantCulture, out var firVal) ? firVal : 0x44;
            if (seedF < 0) seedF = 0; if (seedF > 127) seedF = 127; // FIR 合法范围 0x00~0x7F
            int seedFreq = I2("Calibration", "SeedFreqKHZ", 0); // 保存标定值时的锁频频率（kHz），0=未保存（锚点回退用第一校准点频率）
            double seedPwr = D2("Calibration", "SeedPowerDbM", 0); // 种子参考功率（dBm），0=未保存（锚点跳过发射异常校验）
            c["seed"] = new JObject { ["scdac"] = seedS, ["lpf"] = seedL, ["res"] = seedR, ["fir"] = seedF, ["freqKhz"] = seedFreq, ["power"] = seedPwr };
            c["seedCheckTolDb"] = D2("Calibration", "SeedCheckTolDb", (double)c["seedCheckTolDb"]);

            c["reader"]["com"] = Get("Reader", "ComPort", (string)c["reader"]["com"]);
            c["reader"]["baud"] = I2("Reader", "BaudRate", (int)c["reader"]["baud"]);
            c["meter"]["enable"] = BW("Meter", "Enable", (bool)c["meter"]["enable"]);
            // 功率计选型唯一依据：ini [Meter] Type（N1911A/N9000A/N9030B/XSA 系列/Serial/Sim）
            c["meter"]["type"] = Get("Meter", "Type", (string)c["meter"]["type"]);
            c["meter"]["visaAddr"] = Get("Meter", "VisaAddress", (string)c["meter"]["visaAddr"]);
            c["meter"]["lineLoss"] = D2("Meter", "LineLoss", (double)c["meter"]["lineLoss"]);
            // 频谱仪关键参数（仅 NSA/XSA 系列生效）
            c["meter"]["saSpan"] = D2("Meter", "SASpanHz", (double)c["meter"]["saSpan"]);
            c["meter"]["saRbw"] = D2("Meter", "SARbwHz", (double)c["meter"]["saRbw"]);
            c["meter"]["saAttAuto"] = BW("Meter", "SAAttAuto", true);
            // 频谱仪读数期间冻结迹线（VIEW）：保证 Marker 读数期间数据保持，读完自动恢复刷新
            c["meter"]["viewMode"] = BW("Meter", "ViewMode", true);
            c["meter"]["saRlev"] = D2("Meter", "SARlevDb", (double)c["meter"]["saRlev"]);
            c["meter"]["saScale"] = D2("Meter", "SaScaleDb", (double)c["meter"]["saScale"]);   // 频谱仪幅度刻度/格 dB（0=不下发）

            // 校准验证流程（[CalibTest]）：全部由 Enable 控制；误差标准独立于 [Calibration]
            c["calibTest"]["enable"] = BW("CalibTest", "Enable", true);
            c["calibTest"]["calibAgain"] = BW("CalibTest", "CalibAgain", false);
            c["calibTest"]["calibCountMax"] = I2("CalibTest", "CalibCountMax", 3);
            c["calibTest"]["antChannel"] = I2("CalibTest", "AntChannel", 0);
            c["calibTest"]["firTuneTolDb"] = D2("CalibTest", "FirTuneTolDb", 1.5);   // 重校准误差容忍度 M：|验证误差|≤M 未入带 → 仅微调 FIR
            c["calibTest"]["errMin"] = D2("CalibTest", "ErrorMin", -0.1);
            c["calibTest"]["errMax"] = D2("CalibTest", "ErrorMax", 0.7);
            c["calibTest"]["resetWaitMs"] = I2("CalibTest", "ResetWaitMs", 1500);
            // [UI] 界面可选项
            c["ui"]["showScanTab"] = BW("UI", "ShowScanTab", false);
            // 校准提速配置
            c["seedTable"]["enable"] = BW("Calibration", "SeedTableEnable", true);
            {
                string sp = Get("Calibration", "SeedTablePath", "").Trim();
                if (sp.Length == 0) sp = System.IO.Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "FM13RD1618CalibSeed.csv");
                c["seedTable"]["path"] = sp;
            }
            c["deltaRegWrite"] = BW("Calibration", "DeltaRegWrite", false);

            c["gain"]["scdac"] = Get("GainTable", "SCDAC", (string)c["gain"]["scdac"]);
            c["gain"]["lpf"] = Get("GainTable", "LPF", (string)c["gain"]["lpf"]);
            c["gain"]["resStepDb"] = D2("GainTable", "RESATT_STEP_DB", (double)c["gain"]["resStepDb"]);
            c["gain"]["firDefault"] = Get("GainTable", "FIR_DEFAULT", (string)c["gain"]["firDefault"]);
            // TX_FIR 调节窗口（十六进制）：数字功率精调范围，超出由模拟寄存器换档拉回
            c["gain"]["firMin"] = (int)ParseHex(Get("GainTable", "FirMin", "0x20"), 0x20);
            c["gain"]["firMax"] = (int)ParseHex(Get("GainTable", "FirMax", "0x60"), 0x60);
            if ((int)c["gain"]["firMin"] < 0 || (int)c["gain"]["firMax"] > 0x7F || (int)c["gain"]["firMin"] >= (int)c["gain"]["firMax"])
            { c["gain"]["firMin"] = 0x20; c["gain"]["firMax"] = 0x60; }

            c["oem"]["saveEnable"] = BW("OEM", "SaveEnable", true);
            c["oem"]["baseAddr"] = (long)ParseHex(Get("OEM", "BaseAddr", "0x1076"), 0x1076);
            c["oem"]["addrStep"] = I2("OEM", "AddrStep", 4);
            c["oem"]["fields"] = Get("OEM", "FieldOrder", (string)c["oem"]["fields"]);

            c["simpleMode"] = BW("Simple", "SimpleMode", false);
            c["iniExists"] = true;
            return c;
        }

        /// <summary>将前端配置 JSON 关键项落盘为 ini。
        /// 防呆：先用默认配置补齐请求中缺失的节/键（旧版前端或部分字段缺失时避免空引用异常，
        /// 且缺失字段按程序默认语义落盘，而不是崩溃或静默写坏 ini）。</summary>
        public void SaveConfig(JObject cfg)
        {
            var def = DefaultConfig();
            foreach (var p in def.Properties())
            {
                if (cfg[p.Name] == null) { cfg[p.Name] = p.Value.DeepClone(); continue; }
                if (p.Value is JObject defObj && cfg[p.Name] is JObject curObj)
                    foreach (var q in defObj.Properties())
                        if (curObj[q.Name] == null) curObj[q.Name] = q.Value.DeepClone();
            }
            Set("Calibration", "FreqPoints", string.Join(";", (cfg["freqPoints"] as JArray)?.Values<double>() ?? new double[0]));
            Set("Calibration", "PwrMin", ((double)cfg["pwrMin"]).ToString(CultureInfo.InvariantCulture));
            Set("Calibration", "PwrMax", ((double)cfg["pwrMax"]).ToString(CultureInfo.InvariantCulture));
                        Set("Calibration", "ErrorMax", ((double)cfg["errMax"]).ToString(CultureInfo.InvariantCulture));
            Set("Calibration", "ErrorMin", ((double)cfg["errMin"]).ToString(CultureInfo.InvariantCulture));
            Set("Calibration", "PowerOffsetDb", ((double)(cfg["powerOffsetDb"] ?? 0d)).ToString(CultureInfo.InvariantCulture));
            Set("Calibration", "CwSettleMs", ((int)(cfg["cwSettleMs"] ?? 100)).ToString());
            Set("Calibration", "CoolDownMs", ((int)cfg["coolDownMs"]).ToString());
            Set("Calibration", "MaxIterations", ((int)cfg["maxIterations"]).ToString());
            // 表驱动校准算法参数（规格 v1.0）
            Set("Calibration", "FirCenter", "0x" + ((int)cfg["firCenter"]).ToString("X2"));
            Set("Calibration", "FirRadius", ((int)cfg["firRadius"]).ToString());
            Set("Calibration", "FirFineRounds", ((int)cfg["firFineRounds"]).ToString());
            Set("Calibration", "GearTries", ((int)(cfg["gearTries"] ?? 4)).ToString());
            Set("Calibration", "AnchorEnable", (bool)(cfg["anchorEnable"] ?? true) ? "1" : "0");
            Set("Calibration", "RtCompEnable", (bool)(cfg["rtCompEnable"] ?? true) ? "1" : "0");
            Set("Calibration", "AnchorShapeWarnDb", ((double)cfg["anchorShapeWarnDb"]).ToString(CultureInfo.InvariantCulture));
            Set("Calibration", "HighPwrDbm", ((double)cfg["highPwrDbm"]).ToString(CultureInfo.InvariantCulture));
            Set("Calibration", "HighPwrFactor", ((double)cfg["highPwrFactor"]).ToString(CultureInfo.InvariantCulture));
            Set("Calibration", "RestoreC44", "0x" + ((long)cfg["restore"]["c44"]).ToString("X8"));
            Set("Calibration", "RestoreC45", "0x" + ((long)cfg["restore"]["c45"]).ToString("X8"));
            Set("Calibration", "RestoreC46", "0x" + ((long)cfg["restore"]["c46"]).ToString("X8"));
            Set("Calibration", "RestoreD44", "0x" + ((long)cfg["restore"]["d44"]).ToString("X8"));
            // 种子统一按完整 32bit 十六进制落盘（含非控制位），与「存为标定值」格式一致
            Set("Calibration", "SeedSCDAC", "0x" + ((int)cfg["seed"]["scdac"]).ToString("X8"));
            Set("Calibration", "SeedLPF", "0x" + ((int)cfg["seed"]["lpf"]).ToString("X8"));
            Set("Calibration", "SeedRES", "0x" + ((int)cfg["seed"]["res"]).ToString("X8"));
            Set("Calibration", "SeedFIR", "0x" + ((int)cfg["seed"]["fir"]).ToString("X2"));
            Set("Calibration", "SeedFreqKHZ", ((int)(cfg["seed"]["freqKhz"] ?? 0)).ToString());
            Set("Calibration", "SeedPowerDbM", ((double)(cfg["seed"]["power"] ?? 0d)).ToString("0.##", CultureInfo.InvariantCulture));
            Set("Calibration", "SeedCheckTolDb", ((double)(cfg["seedCheckTolDb"] ?? 5d)).ToString(CultureInfo.InvariantCulture));
            Set("Reader", "ComPort", (string)cfg["reader"]["com"]);
            Set("Reader", "BaudRate", ((int)cfg["reader"]["baud"]).ToString());
            Set("Meter", "Enable", (bool)(cfg["meter"]["enable"] ?? true) ? "1" : "0");
            Set("Meter", "Type", (string)cfg["meter"]["type"]);
            Set("Meter", "VisaAddress", (string)cfg["meter"]["visaAddr"]);
            Set("Meter", "LineLoss", ((double)cfg["meter"]["lineLoss"]).ToString(CultureInfo.InvariantCulture));
            // 频谱仪关键参数
            Set("Meter", "SASpanHz", ((double)cfg["meter"]["saSpan"]).ToString("0", CultureInfo.InvariantCulture));
            Set("Meter", "SARbwHz", ((double)cfg["meter"]["saRbw"]).ToString("0", CultureInfo.InvariantCulture));
            Set("Meter", "SAAttAuto", (bool)cfg["meter"]["saAttAuto"] ? "1" : "0");
            Set("Meter", "ViewMode", (bool)(cfg["meter"]["viewMode"] ?? true) ? "1" : "0");
            Set("Meter", "SARlevDb", ((double)cfg["meter"]["saRlev"]).ToString(CultureInfo.InvariantCulture));
            Set("Meter", "SaScaleDb", ((double)(cfg["meter"]["saScale"] ?? 5d)).ToString(CultureInfo.InvariantCulture));
            // 校准验证流程（[CalibTest]）
            Set("CalibTest", "Enable", (bool)(cfg["calibTest"]["enable"] ?? true) ? "1" : "0");
            Set("CalibTest", "CalibAgain", (bool)(cfg["calibTest"]["calibAgain"] ?? false) ? "1" : "0");
            Set("CalibTest", "CalibCountMax", ((int)(cfg["calibTest"]["calibCountMax"] ?? 3)).ToString());
            Set("CalibTest", "ErrorMin", ((double)cfg["calibTest"]["errMin"]).ToString(CultureInfo.InvariantCulture));
            Set("CalibTest", "ErrorMax", ((double)cfg["calibTest"]["errMax"]).ToString(CultureInfo.InvariantCulture));
            Set("CalibTest", "ResetWaitMs", ((int)(cfg["calibTest"]["resetWaitMs"] ?? 1500)).ToString());
            Set("CalibTest", "AntChannel", ((int)(cfg["calibTest"]["antChannel"] ?? 0)).ToString());
            Set("CalibTest", "FirTuneTolDb", ((double)(cfg["calibTest"]["firTuneTolDb"] ?? 1.5)).ToString(CultureInfo.InvariantCulture));
            Set("GainTable", "SCDAC", (string)cfg["gain"]["scdac"]);
            Set("GainTable", "LPF", (string)cfg["gain"]["lpf"]);
            Set("GainTable", "RESATT_STEP_DB", ((double)cfg["gain"]["resStepDb"]).ToString(CultureInfo.InvariantCulture));
            Set("GainTable", "FIR_DEFAULT", (string)cfg["gain"]["firDefault"]);
            Set("GainTable", "FirMin", "0x" + ((int)(cfg["gain"]["firMin"] ?? 0x20)).ToString("X2"));
            Set("GainTable", "FirMax", "0x" + ((int)(cfg["gain"]["firMax"] ?? 0x60)).ToString("X2"));
            Set("OEM", "SaveEnable", (bool)cfg["oem"]["saveEnable"] ? "1" : "0");
            Set("OEM", "BaseAddr", "0x" + ((long)cfg["oem"]["baseAddr"]).ToString("X4"));
            Set("OEM", "AddrStep", ((int)cfg["oem"]["addrStep"]).ToString());
            Set("OEM", "FieldOrder", (string)cfg["oem"]["fields"]);
            Set("Simple", "SimpleMode", (bool)cfg["simpleMode"] ? "1" : "0");
            Set("UI", "ShowScanTab", (bool)(cfg["ui"]["showScanTab"] ?? false) ? "1" : "0");
            Set("Calibration", "SeedTableEnable", (bool)(cfg["seedTable"]["enable"] ?? true) ? "1" : "0");
            Set("Calibration", "SeedTablePath", (string)(cfg["seedTable"]["path"] ?? ""));
            Set("Calibration", "DeltaRegWrite", (bool)(cfg["deltaRegWrite"] ?? false) ? "1" : "0");
            Save();
        }

        private int I2(string sec, string key, int def) { return int.TryParse(Get(sec, key), out var v) ? v : def; }
        private double D2(string sec, string key, double def) { return double.TryParse(Get(sec, key), NumberStyles.Float, CultureInfo.InvariantCulture, out var v) ? v : def; }

        /// <summary>端口随机源：静态单例——每次 new Random() 在 .NET Framework 下按 TickCount 播种，
        /// 毫秒内多次调用种子相同，端口重试循环会反复撞同一个端口</summary>
        private static readonly Random _portRnd = new Random();

        public static int PickRandomPort(int min = 21000, int max = 28000)
        {
            lock (_portRnd) return _portRnd.Next(min, max);
        }

        private static long ParseHex(string s, long def)
        {
            if (string.IsNullOrWhiteSpace(s)) return def;
            try
            {
                s = s.Trim();
                return s.StartsWith("0x", StringComparison.OrdinalIgnoreCase)
                    ? Convert.ToInt64(s.Substring(2), 16)
                    : long.Parse(s);
            }
            catch { return def; }
        }
    }
}
