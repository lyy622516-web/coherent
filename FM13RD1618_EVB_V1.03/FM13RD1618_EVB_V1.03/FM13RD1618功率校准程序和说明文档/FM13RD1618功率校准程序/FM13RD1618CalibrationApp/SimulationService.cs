using Newtonsoft.Json.Linq;
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Text;
using System.Threading;
using System.Threading.Tasks;

namespace FM13RD1618CalibrationApp
{
    /// <summary>
    /// 模拟数据层：寄存器/增益表/校准状态机/协议帧日志/OEM 存储
    /// （后续阶段以真实设备驱动替换其内部实现，对外 API 不变）
    /// </summary>
    public class SimulationService : IDisposable
    {
        private readonly EventLog _log;
        private readonly AppSettings _settings;
        private readonly IInstrument _meter;
        private readonly ReaderSerialDriver _reader;
        private readonly object _lock = new object();

        /* 真实读写器是否可用（串口已打开） */
        private bool ReaderReal => _reader != null && _reader.IsOpen;
        private int _lastFreqKhz; // 最近一次锁频频率（kHz），用于功率计测量频率
        private int _lastSetFreqKhz; // 已设置的功率计频率（去重，避免每次测量重复切频）

        public bool ReaderConnected => ReaderReal;
        /// <summary>用户点击「连接设备」成功后的连接标志；未置位时测试/标定操作被拒绝并提示</summary>
        public bool DeviceConnected { get; private set; }
        public void SetDeviceConnected(bool v) { DeviceConnected = v; }

        /* 寄存器当前值（32bit） */
        private uint _scdac = 0, _lpf = 0, _res = 0, _fir = 0x44;

        /* 增益表（dB，负值表示衰减） */
        private static readonly int[] SCDAC_GAIN = { -200, -105, -60, -31 }; // ×10，避免浮点
        private static readonly int[] LPF_GAIN = { -180, -120, -60, 0 };
        private const int RES_STEP_X10 = -20; // 每档 2dB
        private const int BASE_MAX_X10 = 510; // 51.0 dBm 基线

        /* 校准状态 */
        private volatile bool _calibRunning;
        private CancellationTokenSource _cts;
        private readonly ManualResetEventSlim _pauseGate = new ManualResetEventSlim(true);
        private readonly List<JObject> _calibPoints = new List<JObject>();
        // 校准验证（[CalibTest]）状态
        private readonly List<JObject> _calibTestPoints = new List<JObject>();   // 当前轮验证点（实时绘图数据源）
        private readonly List<JObject> _calibTestRounds = new List<JObject>();   // 各轮结论汇总
        private bool _calibTestRunning, _calibTestDone;
        private volatile bool _calibTestPaused;        // 验证暂停（复用校准 _pauseGate 门控）
        private bool _calibTestManual;                 // 本轮验证由界面手动发起（取消源独立于校准 _cts）
        private bool _calibTestAborted;                // 验证被中止：报告回退为校准结果报告
        private CancellationTokenSource _calibTestCts; // 手动验证专用取消源（自动验证复用校准 _cts）
        private int _calibTestRound, _calibTestTotalRounds;
        private string _calibTestVerdict = "";
        private JObject _progress = DefaultProgress();
        private int _runSeq;   // 校准启动轮次（runId）：前端区分「上一轮遗留完成态」与「本轮快速结束/失败」
        private readonly List<JObject> _history = new List<JObject>();
        private JObject[] _oemStore = new JObject[37];

        private static JObject DefaultProgress() => new JObject
        {
            ["running"] = false, ["paused"] = false, ["progress"] = 0,
            ["currentPoint"] = 0, ["totalPoints"] = 0,
            ["target"] = null, ["measured"] = null,
            ["freq"] = null, ["cwOn"] = false, ["steps"] = new JArray(), ["regs"] = new JObject(),
            ["calibTestRunning"] = false, ["calibTestDone"] = false,
            ["calibTestRound"] = 0, ["calibTestTotalRounds"] = 0, ["calibTestVerdict"] = "",
            // error：流程异常终止原因（锚点失败/校准异常，非用户中止）——前端据此在 progress<100 时也能弹结果窗
            ["error"] = ""
        };

        public SimulationService(EventLog log, AppSettings settings, IInstrument meter, ReaderSerialDriver reader)
        {
            _log = log;
            _settings = settings;
            _meter = meter;
            _reader = reader;
            for (int i = 0; i < 37; i++) _oemStore[i] = new JObject { ["reg44"] = 0, ["reg45"] = 0, ["reg46"] = 0, ["fir"] = 0 };
            _log.Push("system", "-", "-", "FM13RD1618 功率校准台已启动" + (ReaderReal ? "（真实读写器 " + reader.ComName + "）" : "（模拟读写器）"));
        }

        /* ---------------- 读写器统一入口：真实串口优先，无硬件回退模拟 ---------------- */
        private bool ReaderRegWrite(byte regType, uint addr, uint val)
        {
            if (ReaderReal) return _reader.RegWrite(regType, addr, val);
            LogReaderWrite((ushort)addr, val);
            return true;
        }
        /// <summary>D1 增量写：只写与上次实际写入值不同的寄存器（保持 46→45→44→D44 标准顺序）。
        /// 基底刷新/手动写寄存器/恢复基底后缓存已失效 → 自动整组重写，保证不会漏写。</summary>
        private bool WritePowerRegsDelta(uint s, uint l, uint r, uint f)
        {
            if (!_deltaRegWrite) return WritePowerRegs(s, l, r, f);   // 默认全量写（最稳）
            var prev = _lastWritten;
            if (prev.HasValue && prev.Value.s == s && prev.Value.l == l && prev.Value.r == r && prev.Value.f == f)
                return true;   // 四个值都未变，无需任何写入
            bool ok = true;
            if (!prev.HasValue || prev.Value.r != r) ok &= ReaderRegWrite(0x00, 0x0C46, r);
            if (!prev.HasValue || prev.Value.l != l) ok &= ReaderRegWrite(0x00, 0x0C45, l);
            if (!prev.HasValue || prev.Value.s != s) ok &= ReaderRegWrite(0x00, 0x0C44, s);
            if (!prev.HasValue || prev.Value.f != f) ok &= ReaderRegWrite(0x00, 0x0D44, f);
            _lastWritten = ok ? (s, l, r, f) : ((uint, uint, uint, uint)?)null;
            return ok;
        }

        private bool ReaderRegRead(byte regType, uint addr, out uint val)
        {
            if (ReaderReal) return _reader.RegRead(regType, addr, out val);
            lock (_lock)
            {
                val = addr == 0x0C44 ? _scdac : addr == 0x0C45 ? _lpf : addr == 0x0C46 ? _res : addr == 0x0D44 ? _fir : 0;
            }
            _log.Push("reader", "tx", Hex(Frame(0x51, 0x00, regType, new byte[] { (byte)addr, (byte)(addr >> 8), (byte)(addr >> 16), 0x00 })),
                "RegRead " + RegName(regType) + " 0x" + addr.ToString("X4"));
            _log.Push("reader", "rx", Hex(Resp(0x51, 0x00, new byte[] { (byte)val, (byte)(val >> 8), (byte)(val >> 16), (byte)(val >> 24) })),
                "值 0x" + val.ToString("X8"));
            return true;
        }
        private bool ReaderLockFreq(int khz)
        {
            if (ReaderReal) return _reader.LockFrequency((uint)khz);
            LogLockFreq(khz);
            return true;
        }
        private bool ReaderSetCW(bool on)
        {
            if (ReaderReal) return _reader.SetCW(on);
            LogCW(on);
            return true;
        }
        private bool ReaderReset()
        {
            if (ReaderReal) return _reader.Reset();
            LogReset();
            return true;
        }
        private bool ReaderOemWrite(int addr, uint val)
        {
            if (ReaderReal) return _reader.RegWrite(ReaderProtocol.P0_OEM, (uint)addr, val);
            LogOEMWrite(addr, val);
            return true;
        }

        /* ---------------- 功率指令路径（校准验证用，真实串口优先，无硬件回退模拟日志）---------------- */
        private bool ReaderSetFixFreq(int khz)
        {
            if (ReaderReal) return _reader.SetFixFreq((uint)khz);
            _log.Push("reader", "tx", Hex(ReaderProtocol.BuildCommand(0x05, 0x5B, 0x00, 0x00,
                new byte[] { 0x00, 0x00, (byte)khz, (byte)(khz >> 8), (byte)(khz >> 16), (byte)(khz >> 24) })),
                "SetFixFreq(0x5B) FCC " + khz + " kHz（模拟）");
            _log.Push("reader", "rx", Hex(ReaderProtocol.BuildResponse(0x85, 0x5B, 0x00, 0x00, null)), "OK");
            return true;
        }
        private bool ReaderSetAntChannel(byte ch)
        {
            if (ReaderReal) return _reader.SetAntChannel(ch);
            _log.Push("reader", "tx", Hex(ReaderProtocol.BuildCommand(0x05, 0x52, 0x00, ReaderProtocol.P0_HOST,
                new byte[] { 0x13, 0x01, 0x00, 0x00, ch, 0x00, 0x00, 0x00 })),
                "SetAntChannel HOST 0x0113=" + ch + "（模拟）");
            _log.Push("reader", "rx", Hex(ReaderProtocol.BuildResponse(0x85, 0x52, 0x00, 0x00, null)), "OK");
            return true;
        }
        private bool ReaderSetTxPowerDbm10(uint dbm10)
        {
            if (ReaderReal) return _reader.SetTxPower(dbm10);
            _log.Push("reader", "tx", Hex(ReaderProtocol.BuildCommand(0x05, 0x52, 0x00, ReaderProtocol.P0_HOST,
                new byte[] { 0x14, 0x01, 0x00, 0x00, (byte)dbm10, (byte)(dbm10 >> 8), (byte)(dbm10 >> 16), (byte)(dbm10 >> 24) })),
                "SetTxPower HOST 0x0114=" + dbm10 + "（" + (dbm10 / 10.0).ToString("F1", CultureInfo.InvariantCulture) + " dBm，模拟）");
            _log.Push("reader", "rx", Hex(ReaderProtocol.BuildResponse(0x85, 0x52, 0x00, 0x00, null)), "OK");
            return true;
        }
        private bool ReaderCwOem(bool on)
        {
            if (ReaderReal) return _reader.SetCwOem(on);
            _log.Push("reader", "tx", Hex(ReaderProtocol.BuildCommand(0x05, 0x52, 0x00, ReaderProtocol.P0_HOST,
                new byte[] { 0x00, 0xF0, 0x00, 0x00, (byte)(on ? 0x17 : 0x18), 0x00, 0x00, 0x00 })),
                (on ? "CW 开场" : "CW 关场") + "（功率指令路径 HST_CMD 0x" + (on ? "17" : "18") + "，模拟）");
            _log.Push("reader", "rx", Hex(ReaderProtocol.BuildResponse(0x85, 0x52, 0x00, 0x00, null)), "OK");
            return true;
        }

        /* 按当前配置重开读写器串口（配置修改后无需重启即生效） */
        public bool EnsureReader(string com, int baud)
        {
            try
            {
                if (_reader == null) return false;
                if (_reader.IsOpen && string.Equals(_reader.ComName, com, StringComparison.OrdinalIgnoreCase)) return true;
                _reader.Close();
                return _reader.Open(com, baud);
            }
            catch { return false; }
        }

        /// <summary>
        /// 断开连接：中止进行中的校准/单步 → 关闭 CW（兜底）→ 关闭读写器串口 → 断开功率计 → 清除连接标志。
        /// 断开后读写器相关操作回退为模拟日志，需重新「连接设备」才能操作真实硬件。
        /// </summary>
        public JObject Disconnect()
        {
            string note = "";
            try
            {
                // 中止进行中的校准（内部会关场并复位状态）；手动校准验证有独立取消源，需一并中止
                if (_calibRunning || _stepActive) { AbortCalibration(); ResetStepCalibration(); note = "（已中止进行中的校准）"; }
                if (_calibTestRunning) { AbortCalibTest(); note = "（已中止进行中的校准验证）"; }
                // 兜底关场（真实串口关闭前保证不再发射）
                try { if (ReaderReal) ReaderSetCW(false); } catch { }
                try { _reader?.Close(); } catch { }
                try { _meter.Disconnect(); } catch { }
                SetDeviceConnected(false);
                lock (_lock) { _progress["cwOn"] = false; }
                _log.Push("system", "-", "-", "已断开连接：读写器串口关闭、功率计断开" + note);
                return new JObject { ["ok"] = true, ["detail"] = "已断开读写器与功率计" + note };
            }
            catch (Exception ex)
            {
                _log.Push("system", "-", "-", "断开连接失败: " + ex.Message);
                return new JObject { ["ok"] = false, ["error"] = ex.Message };
            }
        }

        /* 读写器通信测试：单字节 0x10 握手（回复 0x10） */
        public JObject TestReader()
        {
            var cfg = Config;
            var com = (string)cfg["reader"]["com"];
            var baud = (int)cfg["reader"]["baud"];
            if (string.IsNullOrWhiteSpace(com))
                return new JObject { ["ok"] = false, ["detail"] = "未配置读写器串口（配置→读写器→串口号）" };
            if (!EnsureReader(com, baud))
                return new JObject { ["ok"] = false, ["detail"] = "串口打开失败: " + com + "（可能被占用或不存在）" };
            bool ok = _reader.Ping(1500);
            return new JObject { ["ok"] = ok, ["detail"] = ok
                ? "通信正常：发送 0x10 收到 0x10（" + com + " @" + baud + "）"
                : "串口已打开但无 0x10 应答（" + com + " @" + baud + "），请检查波特率/接线/设备电源" };
        }

        /* 功率计通信测试：自动发现连接 + *IDN?（按当前 [Meter] Type 的实现） */
        public JObject TestMeter()
        {
            bool ok; string detail;
            try { ok = _meter.PingTest(out detail); }
            catch (Exception ex) { ok = false; detail = "异常: " + ex.Message; }
            return new JObject { ["ok"] = ok, ["detail"] = detail ?? "测试失败" };
        }
        private static string RegName(byte t) => t == 0 ? "RFID" : t == 1 ? "HOST" : t == 2 ? "OEM" : "RFU";

        /* 模拟功率计按当前寄存器组合同步模型输出（真实设备由功率计实测，无需此步） */
        private void SyncSimMeter(uint s, uint l, uint r, uint f)
        {
            if (_meter is InstrumentSimulator sim)
                sim.LastTarget = Math.Round((BASE_MAX_X10 + SCDAC_GAIN[s] + LPF_GAIN[l] + (int)r * RES_STEP_X10 + FirGainX10(f)) / 10.0, 2);
        }

        public JObject Config => _settings.LoadConfig();

        /// <summary>功率计是否启用（ini [Meter] Enable）：false 时屏蔽一切取功率操作，读写器操作不受影响</summary>
        public bool MeterEnabled
        {
            get
            {
                try
                {
                    var m = Config["meter"];
                    return m == null || m["enable"] == null || (bool)m["enable"];
                }
                catch { return true; }
            }
        }

        /* ---------------- 协议帧 ---------------- */
        private static byte Bcc(byte[] buf)
        {
            byte c = 0;
            for (int i = 1; i < buf.Length - 2; i++) c ^= buf[i];
            return c;
        }
        private static byte[] Frame(byte ins, byte pid, byte p0, byte[] data)
        {
            var body = new byte[4 + (data?.Length ?? 0)];
            body[0] = 0x05; body[1] = ins; body[2] = pid; body[3] = p0;
            if (data != null) Array.Copy(data, 0, body, 4, data.Length);
            var buf = new byte[body.Length + 7]; // 5 头 + body + BCC + ETX
            buf[0] = 0x02; buf[1] = 0x00; buf[2] = 0x01;
            buf[3] = (byte)(body.Length & 0xFF); buf[4] = (byte)((body.Length >> 8) & 0xFF);
            Array.Copy(body, 0, buf, 5, body.Length);
            buf[buf.Length - 2] = Bcc(buf);
            buf[buf.Length - 1] = 0x03;
            return buf;
        }
        private static byte[] Resp(byte ins, byte sta, byte[] data)
        {
            var body = new byte[4 + (data?.Length ?? 0)];
            body[0] = 0x85; body[1] = ins; body[2] = 0x00; body[3] = sta;
            if (data != null) Array.Copy(data, 0, body, 4, data.Length);
            var buf = new byte[body.Length + 7]; // 5 头 + body + BCC + ETX
            buf[0] = 0x02; buf[1] = 0x00; buf[2] = 0x01;
            buf[3] = (byte)(body.Length & 0xFF); buf[4] = (byte)((body.Length >> 8) & 0xFF);
            Array.Copy(body, 0, buf, 5, body.Length);
            buf[buf.Length - 2] = Bcc(buf);
            buf[buf.Length - 1] = 0x03;
            return buf;
        }
        private static string Hex(byte[] buf) => string.Join(" ", buf.Select(b => b.ToString("X2")));
        private static string Now() => DateTime.Now.ToString("HH:mm:ss.fff");

        private void LogReaderWrite(ushort reg, uint val32)
        {
            var d = new byte[] { (byte)reg, (byte)(reg >> 8), (byte)(reg >> 16), 0x00, (byte)val32, (byte)(val32 >> 8), (byte)(val32 >> 16), (byte)(val32 >> 24) };
            _log.Push("reader", "tx", Hex(Frame(0x52, 0x00, 0x00, d)),
                "RegWrite RFID 0x" + reg.ToString("X4") + " = 0x" + val32.ToString("X8"));
            _log.Push("reader", "rx", Hex(Resp(0x52, 0x00, null)), "OK");
        }
        private void LogLockFreq(int khz)
        {
            _log.Push("reader", "tx", Hex(Frame(0x52, 0x00, 0x01, new byte[] { 0x0A, 0x01, 0, 0, (byte)khz, (byte)(khz >> 8), (byte)(khz >> 16), (byte)(khz >> 24) })), "HOST 0x010A = " + khz + " kHz（锁频）");
            _log.Push("reader", "rx", Hex(Resp(0x52, 0x00, null)), "OK");
            _log.Push("reader", "tx", Hex(Frame(0x52, 0x00, 0x01, new byte[] { 0x08, 0x01, 0, 0, 0x01, 0x01, 0, 0 })), "HOST 0x0108 = 0x0101（精确频率）");
            _log.Push("reader", "rx", Hex(Resp(0x52, 0x00, null)), "OK");
            _log.Push("reader", "tx", Hex(Frame(0x52, 0x00, 0x01, new byte[] { 0x00, 0xF0, 0, 0, 0x27, 0, 0, 0 })), "HOST 0xF000 = 0x27（CMD_SET_FREQUENCY）");
            _log.Push("reader", "rx", Hex(Resp(0x52, 0x00, null)), "OK");
        }
        private void LogCW(bool on)
        {
            var d = on
                ? new byte[] { 0x00, 0xF0, 0, 0, 0x0A, 0, 0, 0 }  // HOST 0xF000 = 0x0A（开场）
                : new byte[] { 0x00, 0xF0, 0, 0, 0x18, 0, 0, 0 }; // HOST 0xF000 = 0x18（关场）
            _log.Push("reader", "tx", Hex(Frame(0x52, 0x00, 0x01, d)),
                on ? "CW 开场（HOST 0xF000=0x0A）" : "CW 关场（HOST 0xF000=0x18）");
            _log.Push("reader", "rx", Hex(Resp(0x52, 0x00, null)), "OK");
        }
        private void LogMeterMeasure(double measured)
        {
            _log.Push("meter", "tx", "FETCh:SCALar:POWer:AC?", "功率计取数");
            _log.Push("meter", "rx", "+" + measured.ToString("E8", CultureInfo.InvariantCulture), "读数 " + measured.ToString("F2") + " dBm");
        }
        private void LogOEMWrite(int addr, uint val32)
        {
            var d = new byte[] { (byte)addr, (byte)(addr >> 8), (byte)(addr >> 16), 0x00, (byte)val32, (byte)(val32 >> 8), (byte)(val32 >> 16), (byte)(val32 >> 24) };
            _log.Push("reader", "tx", Hex(Frame(0x52, 0x00, 0x02, d)),
                "OEM 写 0x" + addr.ToString("X4") + " = 0x" + val32.ToString("X8"));
            _log.Push("reader", "rx", Hex(Resp(0x52, 0x00, null)), "OK");
        }

        /* ---------------- 增益模型 ---------------- */
        private static int SetBits(uint val, int hi, int lo, int code)
        {
            uint mask = (uint)(((1 << (hi - lo + 1)) - 1) << lo);
            return (int)((val & ~mask) | ((uint)(code << lo) & mask));
        }
        private static int GetBits(uint val, int hi, int lo) => (int)((val >> lo) & ((1u << (hi - lo + 1)) - 1));

        private static double FirGain(int code)
        {
            double g = 1;
            for (int b = 0; b <= 6; b++) if (((code >> b) & 1) != 0) g += 1.0 / Math.Pow(2, 6 - b);
            return 10 * Math.Log10(g);
        }

        /// <summary>FIR 名义增益斜率（dB/码，理论模型）：功率遍历冷入界搜索估算入界码用</summary>
        internal static double FirSlopeDbPerCode(int code)
        {
            int c = Math.Max(0, Math.Min(0x7E, code));
            return FirGain(c + 1) - FirGain(c);
        }

        private static int TotalAttenX10(int s, int l, int r) => SCDAC_GAIN[s] + LPF_GAIN[l] + r * RES_STEP_X10;

        /* SCDAC/LPF/RES 三档组合产生的总增益（×10 dB），FIR 增益单算 */
        private static int CoarseGainX10(int s, int l, int r) => BASE_MAX_X10 + SCDAC_GAIN[s] + LPF_GAIN[l] + r * RES_STEP_X10;

        /* 寄存器组合的总理论输出（×10 dB）：基线 + SCDAC/LPF/RES 衰减 + FIR 增益 */
        private static int ComboGainX10(int s, int l, int r, int f) => CoarseGainX10(s, l, r) + FirGainX10((uint)f);

        /* SCDAC/LPF/RES 粗调：找"不超过修正目标且最接近"的组合（留出 FIR 上调空间）。
           策略：粗调只能往下走（SCDAC/LPF/RES 全是衰减），FIR 只能往上补（增益恒≥0），
           所以粗调档应让 粗调输出 ≤ 目标，残差由 FIR 上补；若所有档都 > 目标（目标很高），
           则退化为取绝对最接近的档。 */
        private static (int s, int l, int r) CalcCoarseCombo(int needGainX10)
        {
            // needGainX10 已含 FIR=0x44 的预期，粗调目标 = needGainX10 - fir44（粗调单独要达到的）
            int fir44 = FirGainX10(0x44);
            int coarseTarget = needGainX10 - fir44;
            int bestLe = int.MinValue; (int, int, int) bestLeCombo = (3, 3, 15); // 不超过目标的最佳（FIR 上补）
            int bestAbs = int.MaxValue; (int, int, int) bestAbsCombo = (3, 3, 0); // 绝对最接近（兜底）
            for (int s = 0; s < 4; s++) for (int l = 0; l < 4; l++) for (int r = 0; r < 16; r++)
            {
                int g = CoarseGainX10(s, l, r);
                if (g <= coarseTarget && g > bestLe) { bestLe = g; bestLeCombo = (s, l, r); }
                int diff = Math.Abs(g - coarseTarget);
                if (diff < bestAbs) { bestAbs = diff; bestAbsCombo = (s, l, r); }
            }
            // 优先用"不超过目标"的档（让 FIR 上补）；若无（目标超过所有档的最大输出），用绝对最接近
            return bestLe > int.MinValue ? bestLeCombo : bestAbsCombo;
        }

        /* TX_FIR 直接解析反解：给定需要的 FIR 增益（×10 dB），贪心从高位(bit6)到低位(bit0)选取，
           使累计增益最接近目标。FIR 增益单调递增，无需步进扫描 128 档 */
        private static int SolveFirForGain(int needFirGainX10)
        {
            if (needFirGainX10 <= 0) return 0;
            int bestCode = 0; double bestGain = 0; int bestDiff = int.MaxValue;
            int cur = 0; double g = 1.0;
            // bit6=1/2 ... bit0=1/128，从高位到低位贪心：若加上该位更接近目标则取
            for (int b = 6; b >= 0; b--)
            {
                double add = 1.0 / Math.Pow(2, 6 - b);
                double gTry = g + add;
                int gainTryX10 = (int)Math.Round(100 * Math.Log10(gTry)); // ×10 dB
                int diffTry = Math.Abs(gainTryX10 - needFirGainX10);
                int diffCur = Math.Abs((int)Math.Round(100 * Math.Log10(g)) - needFirGainX10);
                // 贪心：取该位若不偏离目标（允许相等以累积更精细的低位）
                if (diffTry <= diffCur) { cur |= (1 << b); g = gTry; }
                if (diffTry < bestDiff) { bestDiff = diffTry; bestCode = cur; bestGain = gTry; }
            }
            // 最终再校验：当前累积 cur 与不取最后一位谁更近
            int curGainX10 = (int)Math.Round(100 * Math.Log10(g));
            if (Math.Abs(curGainX10 - needFirGainX10) < bestDiff) bestCode = cur;
            return bestCode;
        }

        /* FIR 最大增益（×10 dB）：0x7F≈4.5dB，用于判断 FIR 是否够补残差；超出则钳制到边界 */
        private static readonly int FIR_GAIN_MAX_X10 = FirGainX10(0x7F);

        /* 完整组合计算（带模型偏差修正）：SCDAC/LPF/RES 粗调选"不超过目标"的档（留 FIR 上补空间），
           残差由 FIR 解析求解补足；FIR 补不到（超出 0x7F）则钳制并接受该残差。
           needGainX10: 期望输出（×10 dB）
           modelOffsetX10: 模型与实际的系统偏差（实测-模型，×10 dB），用于修正理论推算
           返回 (s,l,r,f) 及各阶段说明 */
        private static (int s, int l, int r, int f, string desc) CalcComboFast(int needGainX10, int modelOffsetX10)
        {
            // 修正后的目标（消除模型系统偏差）
            int needCorrected = needGainX10 - modelOffsetX10;
            // 粗调：选 CoarseGain ≤ needCorrected 且最接近的档（FIR 只能加不能减，故粗调往下留余量）
            var coarse = CalcCoarseCombo(needCorrected);
            int coarseOut = CoarseGainX10(coarse.s, coarse.l, coarse.r);
            // FIR 需要补的增益 = 目标 - 粗调输出（≥0，因粗调档 ≤ 目标）
            int needFirGainX10 = needCorrected - coarseOut;
            int f;
            string firNote;
            if (needFirGainX10 <= 0) { f = 0; firNote = "无需补"; } // 粗调已到/超目标（粗调档恰等于目标）
            else if (needFirGainX10 >= FIR_GAIN_MAX_X10)
            {
                f = 0x7F; // FIR 补不到，钳制到最大，接受残差
                firNote = "补不足→钳0x7F";
            }
            else { f = SolveFirForGain(needFirGainX10); firNote = "解析解"; }
            int firOut = FirGainX10((uint)f);
            int finalOut = coarseOut + firOut;
            string desc = "粗调(" + coarse.s + "/" + coarse.l + "/" + coarse.r + ")=" + (coarseOut / 10.0).ToString("F1") +
                " 需FIR+" + (needFirGainX10 / 10.0).ToString("0.0") + "dB[" + firNote + "]→FIR=0x" + f.ToString("X2") + "(" + (firOut / 10.0).ToString("F2") + "dB) 输出" + (finalOut / 10.0).ToString("F2");
            return (coarse.s, coarse.l, coarse.r, f, desc);
        }

        private (int s, int l, int r, int f) CalcRegs(double target)
        {
            int needX10 = (int)Math.Round(target * 10); // 期望输出 ×10 dB
            var r = CalcComboFast(needX10, 0);
            return (r.s, r.l, r.r, r.f);
        }

        /// <summary>档位码 → 完整 32bit 寄存器值：以回读基底为基础，SetBits 只改控制位（SCDAC bit[9:8]、
        /// LPF bit[5:4]、RES bit[7:4]、FIR bit[6:0]），基底其余位原样保留，严禁整值覆盖。</summary>
        private (uint s, uint l, uint r, uint f) ComboToValues((uint b44, uint b45, uint b46, uint bD44) b, (int s, int l, int r, int f) c) => (
            (uint)SetBits(b.b44, 9, 8, c.s), (uint)SetBits(b.b45, 5, 4, c.l), (uint)SetBits(b.b46, 7, 4, c.r), (uint)SetBits(b.bD44, 6, 0, c.f));

        private double SimulateMeasured(double target, (int s, int l, int r, int f) combo, int iter)
        {
            var rnd = new Random();
            double basePwr = BASE_MAX_X10 / 10.0 + (TotalAttenX10(combo.s, combo.l, combo.r) + (int)Math.Round(FirGain(combo.f) * 10)) / 10.0;
            basePwr += rnd.NextDouble() * 0.3 - 0.15;
            double residual = (1.0 / (iter + 1)) * (rnd.NextDouble() - 0.5);
            return Math.Max(-40, basePwr + residual);
        }

        private List<(double freq, double target)> BuildPointList(JObject cfg)
        {
            var list = new List<(double, double)>();
            foreach (var f in (cfg["freqPoints"] as JArray).Values<double>())
            {
                // 功率步进固定 1 dB（整数 dBm 档，与 OEM 档位对齐；ini 已移除 PwrStep 配置）
                double max = (double)cfg["pwrMax"], min = (double)cfg["pwrMin"];
                for (double p = max; p >= min - 1e-9; p -= 1)
                    list.Add((f, Math.Round(p * 100) / 100));
            }
            return list;
        }

        /* ---------------- 标定锚点与标准写序 ---------------- */

        /// <summary>按标准顺序写 4 个功率寄存器（值为完整 32bit，含基底其它位）：模拟 0x0C46→0x0C45→0x0C44（RES→LPF→SCDAC），再数字 0x0D44</summary>
        private bool WritePowerRegs(uint s, uint l, uint r, uint f)
        {
            return ReaderRegWrite(0x00, 0x0C46, r) && ReaderRegWrite(0x00, 0x0C45, l) &&
                   ReaderRegWrite(0x00, 0x0C44, s) && ReaderRegWrite(0x00, 0x0D44, f);
        }

        /* ---------------- 两阶段逼近算法 ----------------
           标定点（≥30dBm 模拟组合）为大功率基准，功率从大到小校准：
           Phase A（纯 FIR 快速路径）：残差在 FIR 当前剩余可达范围内（FIR 窗口 [FirMin,FirMax] 默认 0x20~0x60，
             增益 1.76~3.98dB）→ 只调 TX_FIR_GAIN 一步解（数字增益模型解析求解）。大功率点通常 1 轮收敛。
           Phase B（模拟换档 + FIR 回中）：残差超出 FIR 窗口 → FIR 重置工作重心 0x44（残差按回中增益差补偿），
             RES（0x0C46，实测自适应斜率）优先换档吸收大残差；RES 到边界且残差仍超出 FIR 半窗 → LPF（0x0C45）
             兜底换档；仍不够 → SCDAC（0x0C44）；剩余碎头（<1dB）由 FIR 从 0x44 双向精调。
           小功率点靠 Phase B 模拟组合调整；LPF/SCDAC 仅作 RES 边界兜底。 */
        private const int RES_STEP_UP_X10 = 20;    // RES 模型初值：每档 -2dB（×10 dB，实测自适应会纠正）
        private const int FIR_DEFAULT_CODE = 0x44; // FIR 工作重心（Phase B 回中值）
        private const int FIR_MIN_CODE = 0x20;     // FIR 窗口默认下限（增益 ≈1.76dB）
        private const int FIR_MAX_CODE = 0x60;     // FIR 窗口默认上限（增益 ≈3.98dB）

        /// <summary>RES 实测 dB/档（×10，带符号）。初始 -20（模型），每轮用实测自动校准。</summary>
        private int _resStepDbX10 = -RES_STEP_UP_X10;
        /// <summary>FIR 调节窗口（ini [GainTable] FirMin/FirMax 可配，默认 0x20~0x60）</summary>
        private int _firMin = FIR_MIN_CODE, _firMax = FIR_MAX_CODE;

        /// <summary>从配置加载 FIR 窗口（每轮校准开始时调用一次）</summary>
        private void LoadFirRange()
        {
            try
            {
                var g = Config["gain"];
                int mn = g["firMin"] == null ? FIR_MIN_CODE : (int)g["firMin"];
                int mx = g["firMax"] == null ? FIR_MAX_CODE : (int)g["firMax"];
                if (mn < 0 || mx > 0x7F || mn >= mx) { mn = FIR_MIN_CODE; mx = FIR_MAX_CODE; }
                _firMin = mn; _firMax = mx;
            }
            catch { _firMin = FIR_MIN_CODE; _firMax = FIR_MAX_CODE; }
        }

        /// <summary>用相邻两轮实测更新 RES 实测斜率（EMA 平滑；仅 |Δ档|≥1 且 |Δ功率|≥0.2dB 时更新，限幅 0.5~6dB/档）</summary>
        private void UpdateResSlope((int s, int l, int r, int f) prev, (int s, int l, int r, int f) cur, double prevM, double curM)
        {
            int dr = cur.r - prev.r;
            double dp = curM - prevM;
            if (dr == 0 || Math.Abs(dp) < 2.0 || Math.Abs(prevM) < 0.001) return;
            int slope = (int)Math.Round(dp * 10.0 / dr);
            if (Math.Abs(slope) < 5 || Math.Abs(slope) > 60) return; // 合理域外视为噪声
            if (Math.Sign(slope) != Math.Sign(_resStepDbX10))
                _resStepDbX10 = slope; // 方向翻转立即采纳
            else
                _resStepDbX10 = (int)Math.Round(_resStepDbX10 * 0.3 + slope * 0.7);
            _log.Push("system", "-", "-", "RES 实测斜率自适应 → " + (_resStepDbX10 / 10.0).ToString("+0.0;-0.0") + " dB/档");
        }

        internal static (int s, int l, int r, int f) StepToward((int s, int l, int r, int f) cur, int needX10, int resStepDbX10, int firMin, int firMax)
        {
            int s = cur.s, l = cur.l, r = cur.r, f = cur.f;
            int center = Math.Max(firMin, Math.Min(firMax, FIR_DEFAULT_CODE)); // 工作重心（窗口内钳位）
            int g = FirGainX10((uint)f);
            int up = FirGainX10((uint)firMax) - g;   // FIR 还能增多少
            int down = g - FirGainX10((uint)firMin); // FIR 还能减多少

            // Phase A：残差在 FIR 剩余可达内 → 纯 FIR 一步解（不动模拟寄存器）
            if ((needX10 > 0 && needX10 <= up) || (needX10 < 0 && -needX10 <= down))
                return (s, l, r, SolveFirInRange(f, needX10, firMin, firMax));

            // Phase B：FIR 回中 0x44（回中引起的增益变化补偿进残差），模拟寄存器吸收大残差
            int need = needX10 - (FirGainX10((uint)center) - g);
            f = center;
            // ① RES（实测斜率）优先换档
            if (need != 0 && resStepDbX10 != 0)
            {
                int n = (int)Math.Round(need / (double)resStepDbX10);
                int rT = r + n;
                if (rT < 0) rT = 0; if (rT > 15) rT = 15;
                need -= (rT - r) * resStepDbX10;
                r = rT;
            }
            // ②③ LPF/SCDAC 仅兜底：RES 到边界且残差仍超出 FIR 半窗（才能被 FIR 精调拉回）
            int halfWin = (FirGainX10((uint)firMax) - FirGainX10((uint)firMin)) / 2 + 2;
            if (Math.Abs(need) > halfWin)
            {
                int bestL = l, bestRem = need;
                for (int t = 0; t < 4; t++)
                {
                    int rem = need - (LPF_GAIN[t] - LPF_GAIN[l]);
                    if (Math.Abs(rem) < Math.Abs(bestRem)) { bestRem = rem; bestL = t; }
                }
                need = bestRem; l = bestL;
            }
            if (Math.Abs(need) > halfWin)
            {
                int bestS = s, bestRem = need;
                for (int t = 0; t < 4; t++)
                {
                    int rem = need - (SCDAC_GAIN[t] - SCDAC_GAIN[s]);
                    if (Math.Abs(rem) < Math.Abs(bestRem)) { bestRem = rem; bestS = t; }
                }
                need = bestRem; s = bestS;
            }
            // ④ 剩余碎头由 FIR 从重心双向精调（超窗则保持重心，组合已因换档而变化，下轮继续）
            if (need != 0)
            {
                int upC = FirGainX10((uint)firMax) - FirGainX10((uint)center);
                int downC = FirGainX10((uint)center) - FirGainX10((uint)firMin);
                if ((need > 0 && need <= upC) || (need < 0 && -need <= downC))
                    f = SolveFirInRange(center, need, firMin, firMax);
            }
            return (s, l, r, f);
        }

        /// <summary>当前 FIR 值在 [fMin,fMax] 内能否覆盖 remainX10 增量</summary>
        private static bool FirCanCover(int f, int remainX10, int fMin, int fMax)
        {
            if (remainX10 == 0) return true;
            int g = FirGainX10((uint)f);
            int hi = Math.Max(f, fMax), lo = Math.Min(f, fMin);
            return remainX10 > 0
                ? FirGainX10((uint)hi) - g >= remainX10
                : g - FirGainX10((uint)lo) >= -remainX10;
        }

        /// <summary>在 FIR 微调范围内解"当前值 + 需求增量"最接近的 FIR 码</summary>
        private static int SolveFirInRange(int curF, int needX10, int fMin, int fMax)
        {
            int target = FirGainX10((uint)curF) + needX10;
            int best = curF, bestDiff = int.MaxValue;
            for (int t = fMin; t <= fMax; t++)
            {
                int diff = Math.Abs(FirGainX10((uint)t) - target);
                if (diff < bestDiff) { bestDiff = diff; best = t; }
            }
            return best;
        }

        /// <summary>带符号误差到误差带 [errMin, errMax] 的距离（0=在带内）</summary>
        private static double DistToBand(double err, double errMin, double errMax)
            => err < errMin ? errMin - err : (err > errMax ? err - errMax : 0);

        /* ---------------- 寄存器读-改-写基底 ----------------
           0x0C44/0x0C45/0x0C46/0x0D44 只有控制位（bit[9:8]/[5:4]/[7:4]/[6:0]）可改，
           其余位为芯片其它功能配置，写入其它值会造成功率输出异常。
           因此所有算法写入都必须：回读当前寄存器值作基底 → SetBits 只改控制位 → 其余位原样保留。 */
        private (uint b44, uint b45, uint b46, uint bD44) _regBase;
        /// <summary>校准种子表（跨模块/跨次运行提速）：上一块板每目标达标的组合作为本次起点</summary>
        private CalibSeedTable _seedTable;
        /// <summary>D1：最近一次实际写入的 4 个完整寄存器值，用于"只写变化项"（null=需全写）</summary>
        private (uint s, uint l, uint r, uint f)? _lastWritten;
        /// <summary>增量写寄存器开关（ini [Calibration] DeltaRegWrite，默认关）：
        /// 开启后仅写变化的寄存器以省串口往返；但若模组在开场/关场时自行改动寄存器，可能漏写，
        /// 收益有限（约 3%）故默认关闭，验证无副作用后再开。</summary>
        private bool _deltaRegWrite;
        /// <summary>逐点递进：上一个功率点的最终档位组合（锚点后=标定种子组合），作为下一个功率点的逼近起点</summary>
        private (int s, int l, int r, int f) _lastCalibCombo = (3, 3, 0, FIR_DEFAULT_CODE);

        /* ---------------- 测量缓存（逐点逼近加速） ----------------
           逐点逼近过程的实测结果 (频率, 组合, 实测功率) 全部记录：某些组合的实测输出
           会落在其它目标功率点的误差带内。后续目标点开始时，优先取同频缓存中
           实测功率距本点目标误差带最近的组合作为起点——已入带的组合首测即达标，
           大幅减少每点迭代轮数。按 (频率,组合) 去重保留最新。 */
        private readonly List<(double freq, double measured, (int s, int l, int r, int f) combo)> _measCache
            = new List<(double, double, (int, int, int, int))>();

        private void RecordMeas(double freq, double measured, (int s, int l, int r, int f) combo)
        {
            lock (_lock)
            {
                int i = _measCache.FindIndex(m => Math.Abs(m.freq - freq) < 0.001 && m.combo == combo);
                if (i >= 0) _measCache[i] = (freq, measured, combo);
                else _measCache.Add((freq, measured, combo));
            }
        }

        /// <summary>同频缓存中实测功率距目标误差带最近的组合；无缓存返回 null</summary>
        private (int s, int l, int r, int f)? NearestCachedCombo(double freq, double target, double errMin, double errMax, out double cachedMeasured)
        {
            cachedMeasured = 0;
            (int s, int l, int r, int f)? best = null;
            double bestDist = double.MaxValue, bestM = 0;
            lock (_lock)
            {
                foreach (var m in _measCache)
                {
                    if (Math.Abs(m.freq - freq) >= 0.001) continue;
                    double d = DistToBand(m.measured - target, errMin, errMax);
                    if (d < bestDist) { bestDist = d; best = m.combo; bestM = m.measured; }
                }
            }
            if (best != null) cachedMeasured = bestM;
            return best;
        }

        /// <summary>回读 4 个功率寄存器当前值作为读-改-写基底；任一失败则沿用上次基底并告警。</summary>
        private (uint b44, uint b45, uint b46, uint bD44) ReadRegBase()
        {
            if (ReaderRegRead(0x00, 0x0C44, out uint b44) && ReaderRegRead(0x00, 0x0C45, out uint b45) &&
                ReaderRegRead(0x00, 0x0C46, out uint b46) && ReaderRegRead(0x00, 0x0D44, out uint bD44))
            {
                _regBase = (b44, b45, b46, bD44);
                _lastWritten = null;   // 基底刷新 → 增量写入缓存失效
                _log.Push("reader", "-", "-", "寄存器基底回读：0x0C44=0x" + b44.ToString("X8") + " 0x0C45=0x" + b45.ToString("X8") +
                    " 0x0C46=0x" + b46.ToString("X8") + " 0x0D44=0x" + bD44.ToString("X8"));
            }
            else
            {
                _log.Push("reader", "-", "-", "功率寄存器回读失败，沿用上次基底（0x0C44=0x" + _regBase.b44.ToString("X8") + " 等）");
            }
            return _regBase;
        }

        /// <summary>
        /// 标定锚点测量（同步）：锁频（seed 频率，缺省用 fallbackFreqMHz 对应 kHz）→ 写标定寄存器（46→45→44→D44）
        /// → 开CW（协议帧 HOST 0xF000=0x0A）→ 等待 cwSettleMs → 测量 P0 → 关场（HOST 0xF000=0x18）。
        /// 发射异常校验：种子保存了参考功率（SeedPowerDbM>0）时，|P0−种子功率| 超过 ±SeedCheckTolDb 判定发射异常，
        /// 返回 false 且 hardFailReason 非空（调用方必须终止校准）。
        /// 输出模型系统偏差 offsetX10 = P0 − 理论模型(标定组合)（×10 dB），供各点首帧推算使用；
        /// 其余失败返回 false 且 hardFailReason 为 null（调用方回退 offset=0 纯理论推算，不阻断校准）。
        /// </summary>
        private bool MeasureSeedAnchor(JObject cfg, double fallbackFreqMHz, out double p0Out, out int offsetX10, out string hardFailReason)
        {
            p0Out = 0; offsetX10 = 0; hardFailReason = null;
            try
            {
                var seed = cfg["seed"];
                uint s = (uint)(int)seed["scdac"], l = (uint)(int)seed["lpf"], r = (uint)(int)seed["res"], f = (uint)(int)seed["fir"];
                int freqKhz = seed["freqKhz"] == null ? 0 : (int)seed["freqKhz"];
                if (freqKhz <= 0) freqKhz = (int)Math.Round(fallbackFreqMHz * 1000);
                double seedPwr = seed["power"] == null ? 0 : (double)seed["power"];
                double tol = cfg["seedCheckTolDb"] == null ? 5.0 : (double)cfg["seedCheckTolDb"];
                _log.Push("system", "-", "-", "标定锚点：seed 寄存器 0x" + s.ToString("X8") + "/0x" + l.ToString("X8") + "/0x" + r.ToString("X8") +
                    "/0x" + f.ToString("X8") + " @ " + freqKhz + " kHz（读-改-写保位后应用控制位）");
                if (!ReaderLockFreq(freqKhz)) { _log.Push("system", "-", "-", "锚点锁频失败，回退理论推算"); return false; }
                lock (_lock) { _lastFreqKhz = freqKhz; _lastSetFreqKhz = 0; }
                try { _meter.SetFrequency(freqKhz * 1000.0); _lastSetFreqKhz = freqKhz; }
                catch (Exception ex) { _log.Push("meter", "-", "-", "锚点设置测量频率失败: " + ex.Message); }
                // ★ 读-改-写保位：先回读模块当前寄存器，再把种子控制位叠加其上——
                //   严禁整值覆盖：种子的非控制位可能为 0，整值写会清零模块的功率使能位，导致 PA 无输出
                int sc = GetBits(s, 9, 8), lc = GetBits(l, 5, 4), rc = GetBits(r, 7, 4), fc = GetBits(f, 6, 0);
                var baseRegs = ReadRegBase();
                var seedVals = ComboToValues(baseRegs, (sc, lc, rc, fc));
                if (!WritePowerRegs(seedVals.s, seedVals.l, seedVals.r, seedVals.f)) { _log.Push("system", "-", "-", "锚点寄存器写入失败，回退理论推算"); return false; }
                lock (_lock) { _scdac = seedVals.s; _lpf = seedVals.l; _res = seedVals.r; _fir = seedVals.f; }
                _regBase = seedVals;   // 写入后的完整值作为后续读-改-写基底（含模块非控制位）
                _lastCalibCombo = (sc, lc, rc, fc); // 第一个功率点从标定组合出发
                _log.Push("reader", "-", "-", "锚点写寄存器（读-改-写保位）：0x0C44=0x" + seedVals.s.ToString("X8") +
                    " 0x0C45=0x" + seedVals.l.ToString("X8") + " 0x0C46=0x" + seedVals.r.ToString("X8") + " 0x0D44=0x" + seedVals.f.ToString("X8") +
                    "（档位 SCDAC=" + sc + " LPF=" + lc + " RES=" + rc + " FIR=0x" + fc.ToString("X2") + "）");
                if (!ReaderSetCW(true)) { _log.Push("system", "-", "-", "锚点开场失败，回退理论推算"); return false; }
                lock (_lock) { _progress["cwOn"] = true; }
                int settle = Math.Max(0, (int)cfg["cwSettleMs"]);
                if (settle > 0) Thread.Sleep(settle);
                SyncSimMeter((uint)sc, (uint)lc, (uint)rc, (uint)fc);
                double p0;
                try { p0 = MeasureOnce(); }
                catch (Exception ex)
                {
                    _log.Push("meter", "-", "-", "锚点测量失败，回退理论推算: " + ex.Message);
                    ReaderSetCW(false);
                    lock (_lock) { _progress["cwOn"] = false; }
                    return false;
                }
                ReaderSetCW(false);
                lock (_lock) { _progress["cwOn"] = false; }
                p0Out = p0;
                // 发射异常校验：锚点实测功率偏离种子参考功率超过容差 → 终止校准（SeedPowerDbM=0 无参考功率，跳过）
                // 参考功率：优先取遍历表对该组合的预测值（与当前板子/环境一致），表内无此组合才回退 ini 标定参考值
                double refPwr = seedPwr;
                string refSrc = "ini标定参考";
                try
                {
                    var tbl = _tableProvider?.Invoke();
                    if (tbl != null && tbl.Count > 0)
                    {
                        foreach (var rw in tbl.Rows)
                            if (rw.S == sc && rw.L == lc && rw.R == rc && rw.F == fc && Math.Abs(rw.Freq - freqKhz / 1000.0) <= 0.01)
                            { refPwr = rw.Power; refSrc = "遍历表该组合"; break; }
                    }
                }
                catch { }
                if (refPwr > 0)
                {
                    double dev = Math.Abs(p0 - refPwr);
                    bool fromTable = refSrc.StartsWith("遍历表");
                    if (dev > tol && fromTable)
                    {
                        // 基准来自刚生成的遍历表：实测明显不符说明链路/模块异常 → 硬性终止
                        hardFailReason = "发射异常：锚点实测 " + p0.ToString("F2") + " dBm 偏离参考 " + refPwr.ToString("F2") +
                            " dBm（来源：" + refSrc + "）达 " + dev.ToString("F2") + " dB（容差 ±" + tol.ToString("0.#") + " dB），校准终止" +
                            "；请确认模块已上电发射、寄存器非控制位未被清零（可用「手动调试→恢复寄存器基底」）";
                        _log.Push("system", "-", "-", hardFailReason);
                        return false;
                    }
                    if (dev > tol)
                    {
                        // 基准来自 ini 标定参考值（易过期，如换板/换线损后）：只告警不终止，
                        // 继续按表选档 + 锚定修正走完流程（避免陈旧参考值把整场校准拦下）
                        AddStep("⚠ 锚点实测 " + p0.ToString("F2") + " dBm 与 ini 标定参考 " + refPwr.ToString("F2") +
                            " dBm 相差 " + dev.ToString("F2") + " dB（超容差 ±" + tol.ToString("0.#") + "）；参考值可能已过期，" +
                            "本次不终止（建议用「存为标定值」更新，或先做功率遍历以便用表预测值校验）", "err");
                        _log.Push("system", "-", "-", "锚点偏差告警（参考来自 ini，不终止）：实测 " + p0.ToString("F2") +
                            " vs 参考 " + refPwr.ToString("F2") + "，偏差 " + dev.ToString("F2") + " dB");
                    }
                    else
                    {
                        _log.Push("system", "-", "-", "锚点发射校验通过：实测 " + p0.ToString("F2") + " dBm vs 参考 " +
                            refPwr.ToString("F2") + " dBm（" + refSrc + "，偏差 " + dev.ToString("F2") + " dB）");
                    }
                }
                offsetX10 = (int)Math.Round(p0 * 10) - ComboGainX10(sc, lc, rc, fc);
                RecordMeas(freqKhz / 1000.0, p0, _lastCalibCombo); // 锚点实测入缓存（首点起点即它）
                _log.Push("system", "-", "-", "锚点实测 " + p0.ToString("F2") + " dBm，模型偏差 " + (offsetX10 / 10.0).ToString("+0.0;-0.0;0", CultureInfo.InvariantCulture) + " dB");
                return true;
            }
            catch (Exception ex)
            {
                _log.Push("system", "-", "-", "锚点测量异常，回退理论推算: " + ex.Message);
                try { ReaderSetCW(false); } catch { }
                lock (_lock) { _progress["cwOn"] = false; }
                return false;
            }
        }

        /* ---------------- 校准状态机 ---------------- */
        public void StartCalibration()
        {
            lock (_lock)
            {
                if (_calibRunning) return;
                // 手动校准验证运行中不允许再开校准（两者共用读写器/功率计，需互斥）
                if (_calibTestRunning) return;
                // 单步校准进行中不允许再开校准（与 StartCalibTest/StartScan 一致互斥）
                if (_stepActive) return;
                _calibRunning = true;
                _pauseGate.Set();
                _cts = new CancellationTokenSource();
                _calibPoints.Clear();
                // 清除上一轮校准验证的残留状态：新一轮校准期间报告应显示校准结果，
                // 验证重新开始后（自动或手动）再切换为功率审查报告
                _calibTestPoints.Clear(); _calibTestRounds.Clear();
                _calibTestDone = false; _calibTestAborted = false; _calibTestPaused = false;
                _calibTestVerdict = "";
                lock (_lock) _measCache.Clear(); // 新一轮校准重新积累测量缓存
                _resStepDbX10 = -RES_STEP_UP_X10; // RES 实测斜率重新学习（初值=模型 -2dB/档）
                _progress = DefaultProgress();
                _progress["runId"] = ++_runSeq;   // 本轮运行标识：前端据此判定完成态属于哪一轮
                var cfg = Config;
                _deltaRegWrite = cfg["deltaRegWrite"] != null && (bool)cfg["deltaRegWrite"];
                // 校准种子表：加载（上一块板/上一次校准每目标达标的组合，作为本次每点起测点）
                if (cfg["seedTable"] != null && (bool)cfg["seedTable"]["enable"])
                {
                    _seedTable = CalibSeedTable.Load((string)cfg["seedTable"]["path"]);
                    _log.Push("system", "-", "-", "校准种子表已加载：" + _seedTable.Path + "（" + _seedTable.Count + " 条，作为本次每点起测组合）");
                }
                else _seedTable = null;
                var points = BuildPointList(cfg);
                _progress["totalPoints"] = points.Count;
                _log.Push("system", "-", "-", "校准开始：共 " + points.Count + " 个功率点 × " + ((JArray)cfg["freqPoints"]).Count + " 频率");
                // OEM 未启用时显著提示：校准结果不会写入模组（仅本会话有效），避免误以为已固化
                if (!(bool)cfg["oem"]["saveEnable"])
                {
                    _log.Push("system", "-", "-", "⚠ [OEM] SaveEnable=0：校准结果不会写入模组 OEM/FLASH" +
                        "（界面上电后模组仍用原有功率表）；如需固化请把 ini [OEM] SaveEnable 设为 1");
                }
            }
            Task.Run(() => RunCalibration(_cts.Token));
        }

        private async Task RunCalibration(CancellationToken ct)
        {
            var cfg = Config;
            var points = BuildPointList(cfg);
            double errMin = (double)cfg["errMin"], errMax = (double)cfg["errMax"];
            LoadFirRange(); // 旧 FIR 窗口（仅回退B 两阶段算法与功率扫描使用，默认 0x20~0x60）
            var ap = ReadAlgoParams(cfg);   // 表驱动算法参数（FirCenter/FirRadius/锚定/分段冷却）
            _anchoredFreq = -1;             // 新一轮校准重新锚定
            double kOff = cfg["powerOffsetDb"] != null ? (double)cfg["powerOffsetDb"] : 0d;   // 基线偏移 K：校准逼近目标 = 档位 + K
            int idx = 0;
            try
            {
                // 标定锚点：写标定寄存器 → 开CW → 等待 → 实测锚点功率 → 关场
                // 发射异常（偏离种子参考功率超 ±容差）→ 终止校准；其余失败回退 offset=0 纯理论推算
                double anchorP0;
                int anchorOffsetX10;
                string anchorFail;
                bool anchorOk = MeasureSeedAnchor(cfg, points.Count > 0 ? points[0].freq : 0, out anchorP0, out anchorOffsetX10, out anchorFail);
                if (anchorFail != null)
                {
                    AddStep(anchorFail, "err");
                    // 异常终止原因写入进度：progress 停在 0%，前端必须能凭 error 弹出结果窗而不是永久等待
                    lock (_lock) { _calibRunning = false; _progress["running"] = false; _progress["error"] = anchorFail; }
                    return;
                }
                if (!anchorOk)
                {
                    // 锚点未测成（回退路径）：起点组合仍取 ini 种子，保证"第一点从标定值出发"
                    var sd = cfg["seed"];
                    _lastCalibCombo = (GetBits((uint)(int)sd["scdac"], 9, 8), GetBits((uint)(int)sd["lpf"], 5, 4),
                        GetBits((uint)(int)sd["res"], 7, 4), GetBits((uint)(int)sd["fir"], 6, 0));
                    _regBase = ((uint)(int)sd["scdac"], (uint)(int)sd["lpf"], (uint)(int)sd["res"], (uint)(int)sd["fir"]);
                }
                AddStep(anchorOk
                    ? "标定锚点实测 " + anchorP0.ToString("F2") + " dBm，模型偏差 " + (anchorOffsetX10 / 10.0).ToString("+0.0;-0.0;0") + " dB"
                    : "标定锚点未测成，首帧按理论推算", anchorOk ? "done" : "err");
                if (!anchorOk) anchorOffsetX10 = 0;

            foreach (var pt in points)
            {
                if (ct.IsCancellationRequested) break;
                _pauseGate.Wait(ct);
                idx++;
                // 校准逼近目标 = 功率档位 + K（OEM 固化档位与报告 target 保持原始档位；验证不叠加 K）
                double eff = Math.Round((pt.target + kOff) * 100) / 100;
                lock (_lock)
                {
                    _progress["currentPoint"] = idx;
                    _progress["progress"] = (int)((idx - 1) * 100.0 / points.Count);
                    _progress["freq"] = pt.freq;
                    _progress["target"] = eff;
                    _progress["running"] = true;
                }
                AddStep("[" + pt.freq.ToString(CultureInfo.InvariantCulture) + "MHz] 档位 " + pt.target.ToString("F1") + " dBm" +
                    (Math.Abs(kOff) > 1e-9 ? " → 校准目标 " + eff.ToString("F1") + " dBm（K=" + (kOff >= 0 ? "+" : "") + kOff.ToString("0.##") + "）" : " 目标 " + eff.ToString("F1") + " dBm"));
                if (!ReaderLockFreq((int)Math.Round(pt.freq * 1000)))
                {
                    AddStep("锁频失败，校准终止", "err");
                    _log.Push("system", "-", "-", "锁频失败，校准终止");
                    lock (_lock) { _calibRunning = false; _progress["running"] = false; }
                    return;
                }
                // 功率计按校准频率测量；锁频可能复位寄存器，回读刷新读-改-写基底
                lock (_lock) { _lastFreqKhz = (int)Math.Round(pt.freq * 1000); }
                ReadRegBase();
                try { _meter.SetFrequency(pt.freq * 1000000.0); }
                catch (Exception ex) { _log.Push("meter", "-", "-", "设置测量频率失败: " + ex.Message); }

                // 表锚定（频率变化时一次，2 点实测拟合 Δ(P)=a+b·P）：吸收批次/频点/温度的系统性偏移
                if (ap.AnchorEnable && Math.Abs(_anchoredFreq - pt.freq) > 0.001)
                    await AnchorTableAsync(cfg, pt.freq, ap, ct);

                // 表驱动求解：T0 查表选档(缓存优先) → T1 实测验证 → T2 表局部斜率 FIR 插值
                //            → T3 回退A 实测窗口扫描 → 回退B 两阶段算法；全程取距误差带最近组合
                //            （求解/达标判定按逼近目标 = 档位 + K）
                var res = await SolvePointTableAsync(cfg, (pt.freq, eff), ap, ct, errMin, errMax);
                var combo = res.combo;
                var vals = res.vals;
                double measured = res.measured;
                bool ok = res.ok;
                int iter = res.iterations;
                lock (_lock) { _scdac = vals.s; _lpf = vals.l; _res = vals.r; _fir = vals.f; }

                // 该点结束 → 关场冷却（场已在最后一次测量后关闭，此处兜底再关一次；循环内已按功率分段冷却）
                ReaderSetCW(false);
                lock (_lock) { _progress["cwOn"] = false; }
                int ptCool = Math.Max(0, (int)cfg["coolDownMs"]);
                AddStep("冷却 " + ptCool + " ms", "run");
                await Task.Delay(ptCool, ct).ContinueWith(t => { });
                if (!ok) AddStep("未入带，取全程最接近组合（来源 " + res.source + "）", "err");
                _lastCalibCombo = combo; // 下一功率点从本点最终组合继续递进（无表/缓存失效时的兜底起点）
                var rec = new JObject
                {
                    ["freq"] = pt.freq, ["target"] = pt.target,
                    ["effTarget"] = eff,   // 实际逼近目标（档位 + K；K=0 时与 target 相同）
                    ["measured"] = Math.Round(measured * 100) / 100,
                    ["err"] = Math.Round((measured - eff) * 100) / 100,
                    ["scdac"] = (long)vals.s, ["lpf"] = (long)vals.l, ["res"] = (long)vals.r, ["fir"] = (long)vals.f,
                    ["pass"] = ok, ["iterations"] = iter, ["source"] = res.source
                };
                lock (_lock) _calibPoints.Add(rec);
                _log.Push("system", "-", "-", "[校准点] " + pt.freq.ToString("0.###", CultureInfo.InvariantCulture) + "MHz " +
                    pt.target.ToString("F1") + " dBm：来源=" + res.source + " 实测=" + measured.ToString("F2") +
                    " 误差=" + (measured - pt.target >= 0 ? "+" : "") + (measured - pt.target).ToString("F2") +
                    " 迭代=" + iter + " " + (ok ? "PASS" : "FAIL"));
                if (!(bool)cfg["oem"]["saveEnable"])
                    AddStep("⚠ 未固化 OEM（[OEM] SaveEnable=0）：本次校准结果不会写入模组", "err");
                AddStep("[" + pt.freq.ToString(CultureInfo.InvariantCulture) + "MHz] " + pt.target.ToString("F1") + " dBm " + (ok ? "通过" : "失败"), ok ? "done" : "err");

                // 逐点固化 OEM（该点达标即写，避免测试意外中断导致全部校准结果丢失）：
                // 地址 = BaseAddr + dBm×AddrStep，字段序 0x0C44/0x0D44/0x0C46/0x0C45（与参考工具抓包一致，不写 0x11CE）
                WriteOemForPoint(cfg, pt.target, vals);
                // 种子表更新（仅记录达标点）：供下一块板/下一次校准作为起测组合
                if (ok && _seedTable != null)
                {
                    _seedTable.Set(pt.freq, pt.target, (int)GetBits(vals.s, 9, 8), (int)GetBits(vals.l, 5, 4),
                        (int)GetBits(vals.r, 7, 4), (int)GetBits(vals.f, 6, 0), measured);
                    _seedTable.Save();
                }
            }
            // 校准汇总（测量次数与起测来源分布）：用于评估提速空间与定位"测量花在哪"
            try
            {
                List<JObject> all;
                lock (_lock) all = _calibPoints.ToList();
                var dist = new Dictionary<string, int>();
                int totalIter = 0;
                foreach (var p in all)
                {
                    string sc = p["source"] == null ? "?" : (string)p["source"];
                    dist[sc] = dist.ContainsKey(sc) ? dist[sc] + 1 : 1;
                    totalIter += p["iterations"] == null ? 0 : (int)p["iterations"];
                }
                var parts = new List<string>();
                foreach (var kv in dist) parts.Add(kv.Key + "=" + kv.Value);
                _log.Push("system", "-", "-", "校准汇总：" + all.Count + " 点，共 " + totalIter + " 次测量（平均 " +
                    (all.Count > 0 ? (totalIter / (double)all.Count).ToString("0.0") : "0") + " 次/点），来源分布 " +
                    string.Join("/", parts) + "（seed=跨模块种子 table=查表 cache=本轮缓存 interp=FIR插值 legacy=兜底）");
            }
            catch { }

            // 全部功率点完成：复位模组 → 等待配置延时 → 置标志（界面弹窗"模组已复位"；OEM 已逐点固化，复位使新表生效）
            await ResetModuleAfterCalibAsync(cfg, ct);
            // 重复验证（可选）：复位 → 等待 → 重连 → 逐点验证
            if (!ct.IsCancellationRequested)
                await RunCalibTestAsync(cfg, ct);   // [CalibTest] Enable 内部判定
            lock (_lock) { _progress["progress"] = 100; }
            }
            catch (OperationCanceledException) { AddStep("校准已中止", "err"); }
            catch (Exception ex)
            {
                _log.Push("system", "-", "-", "校准异常: " + ex.Message);
                AddStep("校准异常: " + ex.Message, "err");
                // 中途异常终止也要置 error：progress 未到 100%，前端凭 error 弹结果窗给出出路
                try { lock (_lock) _progress["error"] = "校准异常: " + ex.Message; } catch { }
            }
            finally
            {
                try { ReaderSetCW(false); } catch { }
                CancellationTokenSource doneCts = null;
                lock (_lock)
                {
                    _calibRunning = false;
                    _progress["running"] = false; _progress["paused"] = false; _progress["cwOn"] = false;
                    _progress["calibTestRunning"] = false;
                    // 仅当 _cts 仍是本次运行创建的实例才清理：中止后立即重启时，
                    // 新一轮 StartCalibration 可能已替换 _cts，误清会把新校准的取消源 Dispose 掉导致其永不启动
                    if (_cts != null && _cts.Token == ct) { doneCts = _cts; _cts = null; }
                }
                try { doneCts?.Dispose(); } catch { }
                _pauseGate.Set();
                _log.Push("system", "-", "-", "校准流程结束");
            }
        }

        /// <summary>
        /// 校准流程结束（OEM 已逐点固化）：复位模组使新功率表生效，延时 1s，置 moduleReset 标志供界面弹窗提示。
        /// 仅在 OEM 保存开启时执行。
        /// </summary>
        private async Task ResetModuleAfterCalibAsync(JObject cfg, CancellationToken ct)
        {
            // 校准全部完成 → 必须复位模组，并等待配置的延时（[CalibTest] ResetWaitMs，默认 1500ms）
            // 后才开始功率验证：复位使新功率表生效，并让模组回到确定的初始状态
            int wait = cfg["calibTest"] != null && cfg["calibTest"]["resetWaitMs"] != null
                ? Math.Max(300, (int)cfg["calibTest"]["resetWaitMs"]) : 1500;
            bool oemSaved = (bool)cfg["oem"]["saveEnable"];
            AddStep("校准完成 → 复位模组（等待 " + wait + " ms 后进入功率验证）", "run");
            ReaderReset();
            await Task.Delay(wait, ct).ContinueWith(t => { });
            if (oemSaved) lock (_lock) _progress["moduleReset"] = true;
            _log.Push("system", "-", "-", "模组已复位（等待 " + wait + " ms）" +
                (oemSaved ? "，OEM 已逐点固化" : "，[OEM] SaveEnable=0 未固化 OEM"));
            AddStep("模组已复位（" + wait + " ms）", "done");
        }

        /// <summary>校准测量：统一走 MeasureOnce（含线损补偿 LineLoss，模拟器除外）。
        /// 模拟器时把模型期望值设为 LastTarget；真实功率计测量失败则回退模型值。</summary>
        private double MeasureForCalib(double target, (int s, int l, int r, int f) combo, int iter)
        {
            double model = SimulateMeasured(target, combo, iter);
            if (_meter is InstrumentSimulator sim) sim.LastTarget = model;
            try { return MeasureOnce(); }
            catch (InstrumentException ex)
            {
                _log.Push("meter", "-", "-", "校准测量失败，回退模型值: " + ex.Message);
                return model;
            }
        }

        private void LogReset()
        {
            _log.Push("reader", "tx", Hex(ReaderProtocol.BuildCommand(0x00, 0x0C, 0x00, 0x00, null)), "Reset(0x0C) 程序复位");
            _log.Push("reader", "rx", Hex(Resp(0x0C, 0x00, null)), "OK");
        }

        /// <summary>重复验证：复位 → 等待 → 重连 → 用本次校准寄存器值逐点设置并测量</summary>
        /* ================= 校准验证（[CalibTest]）=================
           校准完成后自动执行（Enable 控制），也可由界面手动发起（manual=true，不受 Enable 限制）：
           逐点写校准记录的寄存器 → 开场 → 等待 → 测量 → 关场，用 [CalibTest] 的误差窗口判定；
           有失败点且 CalibAgain=1 时，对失败点重新查表校准并固化 OEM，
           然后复位模组 + 等待 ResetWaitMs 进入下一轮验证，最多 CalibCountMax 轮。
           验证点实时写入 _calibTestPoints 供界面绘图。 */
        private async Task RunCalibTestAsync(JObject cfg, CancellationToken ct, bool manual = false)
        {
            var t = cfg["calibTest"];
            if (!manual && (t == null || t["enable"] == null || !(bool)t["enable"])) return;
            List<JObject> pts;
            lock (_lock) pts = _calibPoints.Select(x => (JObject)x.DeepClone()).ToList();
            if (pts.Count == 0)
            {
                _log.Push("system", "-", "-", "校准验证跳过：无校准点记录");
                // 置 done：前端在校准完成时已被告知「进入验证」，不置位会永久等待验证完成沿（极简页卡死）
                lock (_lock)
                {
                    _calibTestDone = true; _calibTestRunning = false; _calibTestAborted = true;
                    _progress["calibTestDone"] = true; _progress["calibTestRunning"] = false;
                }
                return;
            }

            double eMin = (double)t["errMin"], eMax = (double)t["errMax"];
            bool again = t["calibAgain"] != null && (bool)t["calibAgain"];
            int maxRounds = t["calibCountMax"] == null ? 3 : Math.Max(1, (int)t["calibCountMax"]);
            int resetWait = t["resetWaitMs"] == null ? 3000 : Math.Max(300, (int)t["resetWaitMs"]);
            var ap = ReadAlgoParams(cfg);

            lock (_lock)
            {
                _calibTestManual = manual;   // 按本次运行归属记录：自动验证期间「终止验证」据此选择正确的取消源
                _calibTestRunning = true; _calibTestDone = false; _calibTestRound = 0;
                _calibTestTotalRounds = maxRounds; _calibTestVerdict = "";
                _calibTestPaused = false; _calibTestAborted = false;
                _calibTestPoints.Clear(); _calibTestRounds.Clear();
                _progress["calibTestRunning"] = true; _progress["calibTestDone"] = false;
                _progress["calibTestTotalRounds"] = maxRounds;
                _progress["calibTestVerdict"] = "";
            }
            _log.Push("system", "-", "-", (manual ? "手动" : "自动") + "校准验证开始：" + pts.Count + " 点，误差窗口 [" +
                eMin.ToString("0.##") + ", " + eMax.ToString("0.##") + "] dB" +
                (again ? "，失败点自动重校准（最多 " + maxRounds + " 轮）" : "，失败点不重校准"));
            AddStep("校准验证开始（功率指令方式：SetFixFreq 锁频 → 0x0113 天线通道 → 0x0114 功率 → 0x17 开场 → 测量 → 0x18 关场，走模组 OEM 功率表）", "run");
            // 功率指令验证依赖模组 OEM 功率表：未固化 OEM 时验证的是模组现有（出厂/旧）表，非本次校准结果
            if (!(bool)cfg["oem"]["saveEnable"])
                AddStep("⚠ [OEM] SaveEnable=0：本次校准未固化 OEM，功率指令验证将反映模组现有功率表（可能全部失败）", "err");
            // 验证前必须复位模组：功率指令走 OEM 表，不复位则模组仍用旧校准数据（自动/手动验证统一保证）
            AddStep("验证前复位模组（使最新 OEM 校准数据生效，等待 " + resetWait + " ms）", "run");
            ReaderReset();
            await Task.Delay(resetWait, ct).ContinueWith(x => { });
            // M 合法性：M 需大于验证误差带半宽，否则「M 内微调」触发区间可能为空
            double tolM = cfg["calibTest"] != null && cfg["calibTest"]["firTuneTolDb"] != null
                ? (double)cfg["calibTest"]["firTuneTolDb"] : 1.5;
            if (tolM <= Math.Max(Math.Abs(eMin), Math.Abs(eMax)))
                AddStep("⚠ [CalibTest] FirTuneTolDb(M)=" + tolM.ToString("0.##") + " 未大于验证误差带半宽 max(|ErrorMin|,|ErrorMax|)=" +
                    Math.Max(Math.Abs(eMin), Math.Abs(eMax)).ToString("0.##") + "，「M 内 FIR 微调」触发区间可能为空，建议增大 M", "err");
            try
            {
                int lastPass = 0, lastFail = 0;
                var roundPts = pts;                     // 本轮待验证点：首轮全部；之后仅上轮失败（已重校准）点
                var finalRecords = new List<JObject>(); // 已通过定稿的点（不再重复验证，供最终汇总/报告）
                for (int round = 1; round <= maxRounds; round++)
                {
                    if (ct.IsCancellationRequested) break;
                    lock (_lock) { _calibTestRound = round; _calibTestPoints.Clear(); _progress["calibTestRound"] = round; }
                    AddStep(round == 1
                        ? "—— 校准验证 第 " + round + "/" + maxRounds + " 轮（全部 " + roundPts.Count + " 点）——"
                        : "—— 校准验证 第 " + round + "/" + maxRounds + " 轮（仅复验上轮失败的 " + roundPts.Count + " 点，已通过点不重复验证）——");
                    await CalibTestRoundAsync(cfg, roundPts, eMin, eMax, round, ct);
                    if (ct.IsCancellationRequested) break;   // 已中止：不再记轮次结论

                    List<JObject> failed;
                    lock (_lock)
                    {
                        failed = _calibTestPoints.Where(x => !(bool)x["pass"]).ToList();
                        lastPass = _calibTestPoints.Count - failed.Count; lastFail = failed.Count;
                        _calibTestRounds.Add(new JObject { ["round"] = round, ["pass"] = lastPass, ["fail"] = lastFail, ["total"] = roundPts.Count });
                        finalRecords.AddRange(_calibTestPoints.Where(x => (bool)x["pass"]));   // 本轮通过 → 定稿
                    }
                    _log.Push("system", "-", "-", "校准验证第 " + round + " 轮：通过 " + lastPass + "/" + roundPts.Count);
                    AddStep("第 " + round + " 轮结论：通过 " + lastPass + "/" + roundPts.Count + (lastFail > 0 ? "，失败 " + lastFail + " 点" : ""), lastFail == 0 ? "done" : "err");
                    if (failed.Count == 0) break;
                    if (!again) { AddStep("CalibAgain=false，跳过重校准", "err"); break; }
                    if (round >= maxRounds) { AddStep("已达最大轮次 " + maxRounds + "，仍有 " + failed.Count + " 点失败", "err"); break; }

                    // ① 重校准失败点（分级：|验证误差| ≤ M 仅微调 FIR 保持模拟档；> M 完整重校准流程）
                    AddStep("重校准 " + failed.Count + " 个失败点（M=" + tolM.ToString("0.##") + " dB 分级）…", "run");
                    double kR = cfg["powerOffsetDb"] != null ? (double)cfg["powerOffsetDb"] : 0d;
                    foreach (var fp in failed)
                    {
                        if (ct.IsCancellationRequested) break;
                        double slotT = (double)fp["target"], effT = Math.Round((slotT + kR) * 100) / 100;
                        double vErr = fp["err"] != null ? (double)fp["err"] : double.MaxValue;
                        var rpt = (freq: (double)fp["freq"], target: effT);
                        if (!ReaderLockFreq((int)Math.Round(rpt.freq * 1000))) { AddStep("重校准锁频失败，跳过该点", "err"); continue; }
                        lock (_lock) { _lastFreqKhz = (int)Math.Round(rpt.freq * 1000); _lastSetFreqKhz = 0; }
                        try { _meter.SetFrequency(rpt.freq * 1000000.0); } catch { }
                        ReadRegBase();
                        // 取该功率档已固化的校准寄存器组合（FIR 微调路径保持模拟档不变）
                        var stored = _lastCalibCombo;
                        lock (_lock)
                        {
                            var rec0 = _calibPoints.FirstOrDefault(x => Math.Abs((double)x["freq"] - rpt.freq) < 1e-6 &&
                                                                       Math.Abs((double)x["target"] - slotT) < 1e-6);
                            if (rec0 != null)
                                stored = ((int)GetBits((uint)(long)rec0["scdac"], 9, 8), (int)GetBits((uint)(long)rec0["lpf"], 5, 4),
                                    (int)GetBits((uint)(long)rec0["res"], 7, 4), (int)GetBits((uint)(long)rec0["fir"], 6, 0));
                        }
                        PointResult rr;
                        string grade;
                        if (Math.Abs(vErr) <= tolM)
                        {
                            grade = "FIR微调（验证误差 " + (vErr >= 0 ? "+" : "") + vErr.ToString("F2") + " ≤ M）";
                            AddStep("重校准 " + slotT.ToString("F1") + " dBm：" + grade + " → 保持模拟档，仅微调 0xD44 逼近", "run");
                            rr = await FirTuneRecalibAsync(cfg, rpt.freq, effT, stored, ct, (double)cfg["errMin"], (double)cfg["errMax"], ap);
                            if (!rr.ok)
                            {
                                // FIR 微调未收敛（孔径用尽/斜率不可用）：升级完整重校准流程
                                AddStep("FIR 微调未入带（" + slotT.ToString("F1") + " dBm）→ 升级完整重校准流程", "err");
                                rr = await SolvePointTableAsync(cfg, rpt, ap, ct, (double)cfg["errMin"], (double)cfg["errMax"]);
                                grade = "完整流程（微调升级）";
                            }
                        }
                        else
                        {
                            grade = "完整流程（验证误差 " + (vErr >= 0 ? "+" : "") + vErr.ToString("F2") + " > M）";
                            AddStep("重校准 " + slotT.ToString("F1") + " dBm：" + grade, "run");
                            rr = await SolvePointTableAsync(cfg, rpt, ap, ct, (double)cfg["errMin"], (double)cfg["errMax"]);
                        }
                        WriteOemForPoint(cfg, slotT, rr.vals);
                        AddStep("重校准 " + slotT.ToString("F1") + " dBm（目标 " + effT.ToString("F1") + "，" + grade + "）：" + (rr.ok ? "达标" : "仍未达标") +
                            "（实测 " + rr.measured.ToString("F2") + " dBm，来源 " + rr.source + "）", rr.ok ? "done" : "err");
                        // 更新该点的校准记录（供报告/下一轮使用）
                        lock (_lock)
                        {
                            var rec = _calibPoints.FirstOrDefault(x => Math.Abs((double)x["freq"] - rpt.freq) < 1e-6 &&
                                                                       Math.Abs((double)x["target"] - slotT) < 1e-6);
                            if (rec != null)
                            {
                                rec["measured"] = Math.Round(rr.measured * 100) / 100;
                                rec["effTarget"] = effT;
                                rec["err"] = Math.Round((rr.measured - effT) * 100) / 100;
                                rec["scdac"] = (long)rr.vals.s; rec["lpf"] = (long)rr.vals.l;
                                rec["res"] = (long)rr.vals.r; rec["fir"] = (long)rr.vals.f;
                                rec["pass"] = rr.ok; rec["source"] = rr.source;
                                rec["recalib"] = (long)((int)(rec["recalib"] ?? 0) + 1);
                            }
                        }
                    }
                    // ② 复位模组 + 等待（每轮重校准后都复位，再进入下一轮验证）
                    AddStep("重校准完成 → 复位模组并等待 " + resetWait + " ms", "run");
                    ReaderReset();
                    await Task.Delay(resetWait, ct).ContinueWith(x => { });
                    _log.Push("system", "-", "-", "重校准后已复位模组，进入第 " + (round + 1) + " 轮验证（仅复验重校准的 " + failed.Count + " 点）");
                    roundPts = failed;   // 下一轮仅复验重校准的点；已通过点不再重复验证（省时）
                }
                int passAll, failAll;
                lock (_lock)
                {
                    // 最终汇总：历史轮通过（定稿）点 + 末轮失败点 = 全量最终状态（报告/图表按全量展示）
                    var lastFailRecs = _calibTestPoints.Where(x => !(bool)x["pass"]).ToList();
                    _calibTestPoints.Clear();
                    foreach (var r in finalRecords) _calibTestPoints.Add((JObject)r.DeepClone());
                    foreach (var r in lastFailRecs) _calibTestPoints.Add((JObject)r.DeepClone());
                    // 排序对齐校准顺序（频率升序、同频功率降序），报告曲线/表格稳定
                    var sorted = _calibTestPoints.OrderBy(x => (double)x["freq"]).ThenByDescending(x => (double)x["target"]).ToList();
                    _calibTestPoints.Clear();
                    _calibTestPoints.AddRange(sorted);
                    passAll = _calibTestPoints.Count(x => (bool)x["pass"]);
                    failAll = _calibTestPoints.Count - passAll;
                    // 被中止的验证不产生结论（0 点也会被误判成 PASS）；报告回退为校准结果报告
                    _calibTestVerdict = ct.IsCancellationRequested ? "" : (failAll == 0 ? "PASS" : "FAIL");
                    _calibTestDone = true; _calibTestRunning = false;
                    _progress["calibTestVerdict"] = _calibTestVerdict;
                    _progress["calibTestDone"] = true; _progress["calibTestRunning"] = false;
                }
                if (ct.IsCancellationRequested)
                {
                    _log.Push("system", "-", "-", "校准验证已中止（已通过 " + passAll + "/" + pts.Count + "）");
                    AddStep("校准验证已中止（已通过 " + passAll + "/" + pts.Count + "）", "err");
                }
                else
                {
                    _log.Push("system", "-", "-", "校准验证结束：" + _calibTestVerdict + "（最终通过 " + passAll + "/" + pts.Count + "）");
                    AddStep("校准验证结束：" + _calibTestVerdict + "（通过 " + passAll + "/" + pts.Count + "）", failAll == 0 ? "done" : "err");
                }
            }
            catch (OperationCanceledException)
            {
                _calibTestAborted = true;   // 中止的验证不完整，报告回退为校准结果报告
                _log.Push("system", "-", "-", "校准验证已中止");
                AddStep("校准验证已中止", "err");
            }
            catch (Exception ex)
            {
                _log.Push("system", "-", "-", "校准验证异常: " + ex.Message);
                AddStep("校准验证异常: " + ex.Message, "err");
            }
            finally
            {
                try { ReaderSetCW(false); } catch { }
                CancellationTokenSource doneCts = null;
                lock (_lock)
                {
                    _calibTestRunning = false; _calibTestDone = true; _calibTestPaused = false;
                    _progress["calibTestRunning"] = false; _progress["calibTestDone"] = true;
                    _progress["cwOn"] = false;
                    // 手动发起的验证：释放独立取消源（自动验证复用校准 _cts，由校准流程统一管理）。
                    // 仅当 _calibTestCts 仍是本次运行创建的实例才清理，防止误清新一次手动验证的取消源
                    if (manual && _calibTestCts != null && _calibTestCts.Token == ct) { doneCts = _calibTestCts; _calibTestCts = null; }
                }
                try { doneCts?.Dispose(); } catch { }
            }
        }

        /* ---------------- 校准验证手动控制（界面「校准验证」页按钮）----------------
           开始：用已有校准结果记录复测（不受 ini Enable 限制，Enable 只控制校准后自动执行）；
           暂停/继续：复用校准的 _pauseGate 门控（手动验证与校准互斥，不会互相干扰）；
           终止：手动验证取消 _calibTestCts；自动验证挂在校准 _cts 上，取消即一并收尾。 */
        public JObject StartCalibTest()
        {
            lock (_lock)
            {
                if (_calibTestRunning)
                    return new JObject { ["ok"] = false, ["error"] = "校准验证已在进行中" };
                if (_calibRunning || _stepActive)
                    return new JObject { ["ok"] = false, ["error"] = "校准正在进行中：请等待校准完成（验证会自动开始），或先中止校准" };
                if (_calibPoints.Count == 0)
                    return new JObject { ["ok"] = false, ["error"] = "暂无校准结果记录：请先完成一次校准，再手动开始验证" };
                _calibTestManual = true;
                // 同步置位防重入：若等线程池任务体内才置位，快速双击会通过上方守卫启动两个验证状态机
                _calibTestRunning = true;
                _calibTestDone = false; _calibTestAborted = false; _calibTestPaused = false;
                _calibTestVerdict = "";
                _calibTestPoints.Clear(); _calibTestRounds.Clear();
                _progress["calibTestRunning"] = true; _progress["calibTestDone"] = false;
                _calibTestCts = new CancellationTokenSource();
                _pauseGate.Set();
                var token = _calibTestCts.Token;   // 先取 Token 再开任务，避免任务启动时字段已被 finally 置空
                var cfg = Config;
                Task.Run(() => RunCalibTestAsync(cfg, token, true));
                return new JObject { ["ok"] = true };
            }
        }

        public void PauseCalibTest()
        {
            if (!_calibTestRunning) return;
            _pauseGate.Reset();
            lock (_lock) { _calibTestPaused = true; _progress["calibTestPaused"] = true; }
        }

        public void ResumeCalibTest()
        {
            if (!_calibTestRunning) return;
            _pauseGate.Set();
            lock (_lock) { _calibTestPaused = false; _progress["calibTestPaused"] = false; }
        }

        public void AbortCalibTest()
        {
            if (!_calibTestRunning) return;
            // 直接置中止标记：等待延时用 ContinueWith 吞掉了取消异常，
            // 仅靠 OperationCanceledException 的话最后一个点可能正常跑完导致标记漏置
            lock (_lock) _calibTestAborted = true;
            try { (_calibTestManual ? _calibTestCts : _cts)?.Cancel(); } catch { }
            _pauseGate.Set();
        }

        /// <summary>验证失败点 FIR 微调重校准（|验证误差| ≤ M 分级路径）：
        /// 保持该功率档已固化的 SCDAC/LPF/RES（当前校准寄存器结果），仅按斜率插值微调 0xD44 实现功率逼近——
        /// 斜率优先取最近两次同组实测（自适应），其次表局部 FIR 斜率；与主流程 T2 同款方法，
        /// 最多 FirFineRounds 轮插值（每轮 1 写 1 测）。孔径用尽/斜率不可用/轮数用尽仍未入带 → 返回 not ok，
        /// 由外层升级完整重校准流程。</summary>
        private async Task<PointResult> FirTuneRecalibAsync(JObject cfg, double freq, double effTarget,
            (int s, int l, int r, int f) stored, CancellationToken ct, double errMin, double errMax, AlgoParams ap)
        {
            var res = new PointResult { source = "firtune", iterations = 0 };
            var combo = stored;
            var table = _tableProvider?.Invoke();
            double measured = 0;
            (int f, double m)? lastSame = null;    // 同组最近一次 (码, 实测)，用于实测斜率
            for (int round = 0; round <= ap.FineRounds; round++)
            {
                ct.ThrowIfCancellationRequested();
                _pauseGate.Wait(ct);
                measured = await MeasureCycleAsync(combo, cfg, ap, ct, effTarget, round);
                RecordMeas(freq, measured, combo);
                res.iterations++;
                UpdateTableCompensation(freq, combo, measured, false, ap.RtCompEnable);
                double err = measured - effTarget;
                bool ok = err >= errMin && err <= errMax;
                AddStep("FIR微调 实测 " + measured.ToString("F2") + " dBm（SCDAC=" + combo.s + " LPF=" + combo.l + " RES=" + combo.r +
                    "h FIR=0x" + combo.f.ToString("X2") + "），误差 " + (err >= 0 ? "+" : "") + err.ToString("F2") + " dB" +
                    (ok ? " ✓ 达标" : ""), ok ? "done" : "");
                if (ok) return Fini(combo, measured, true, res.source, res.iterations);
                // 插值：残差 → FIR 码修正
                double need = effTarget - measured;
                double slope = double.NaN;
                if (lastSame.HasValue && Math.Abs(combo.f - lastSame.Value.f) > 0)
                    slope = (measured - lastSame.Value.m) / (combo.f - lastSame.Value.f);
                if (double.IsNaN(slope) && table != null)
                    slope = table.FirSlopeNear(freq, combo.s, combo.l, combo.r, combo.f);
                if (double.IsNaN(slope) || Math.Abs(slope) < 0.005)
                {
                    AddStep("FIR微调：无可用 FIR 斜率（饱和/无表），停止微调", "err");
                    break;
                }
                int fNew = combo.f + (int)Math.Round(need / slope);
                int fClamped = Math.Max(ap.FirLo, Math.Min(ap.FirHi, fNew));
                if (fClamped == combo.f)
                {
                    AddStep("FIR微调：残差 " + need.ToString("F2") + " dB 超出 FIR 孔径（0x" + combo.f.ToString("X2") + " 已最接近）", "err");
                    break;
                }
                lastSame = (combo.f, measured);
                combo = (combo.s, combo.l, combo.r, fClamped);
                AddStep("FIR微调 → 0x" + fClamped.ToString("X2") + "（需 " + (need >= 0 ? "+" : "") + need.ToString("F2") +
                    " dB，斜率 " + slope.ToString("F3") + " dB/码）", "run");
            }
            return Fini(combo, measured, false, res.source, res.iterations);
        }

        /// <summary>单轮验证（功率指令方式，与原厂工具同口径）：
        /// 锁频 SetFixFreq(0x5B，频段 FCC，频率变化时重发) → 天线通道 0x0113 → 每点发射功率 0x0114←dBm×10
        /// → CW 开场 HST_CMD←0x17 → 等待 → 测量 → 关场 HST_CMD←0x18。
        /// 功率请求走模组 OEM 功率表（校准固化 + 复位后生效），复现真实使用场景；
        /// 评价按 [CalibTest] 误差窗口、原始功率点（不叠加基线偏移 K）。
        /// 验证点实时写入 _calibTestPoints 供界面绘图。</summary>
        private async Task CalibTestRoundAsync(JObject cfg, List<JObject> pts, double eMin, double eMax, int round, CancellationToken ct)
        {
            byte antCh = cfg["calibTest"] != null && cfg["calibTest"]["antChannel"] != null
                ? (byte)Math.Max(0, Math.Min(15, (int)cfg["calibTest"]["antChannel"])) : (byte)0;
            int settle = Math.Max(0, (int)cfg["cwSettleMs"]);
            double lastFreq = -1;
            foreach (var p in pts)
            {
                if (ct.IsCancellationRequested) break;
                _pauseGate.Wait(ct);
                double target = (double)p["target"], freq = (double)p["freq"];
                int freqKhz = (int)Math.Round(freq * 1000);
                // ① 锁频：SetFixFreq 单帧（立即起效；同频多点不重复发）
                if (Math.Abs(freq - lastFreq) > 0.001)
                {
                    if (!ReaderSetFixFreq(freqKhz))
                    {
                        _log.Push("system", "-", "-", "验证点锁频失败: SetFixFreq " + freqKhz + " kHz，跳过该点");
                        AddStep("验证锁频失败（" + freqKhz + " kHz），跳过该点", "err");
                        continue;
                    }
                    lastFreq = freq;
                }
                lock (_lock) { _lastFreqKhz = freqKhz; _lastSetFreqKhz = 0; }
                try { _meter.SetFrequency(freqKhz * 1000.0); _lastSetFreqKhz = freqKhz; }
                catch (Exception ex) { _log.Push("meter", "-", "-", "验证点设置测量频率失败: " + ex.Message); }
                // 进度读数同步（极简运行页/读数卡在验证阶段也显示当前点目标与频率）
                lock (_lock) { _progress["target"] = target; _progress["freq"] = freq; }
                // ② 天线通道 + ③ 发射功率（0x0114←dBm×10，原始档位，不加基线偏移 K）
                if (!ReaderSetAntChannel(antCh)) { AddStep("验证天线通道设置失败，跳过该点", "err"); continue; }
                if (!ReaderSetTxPowerDbm10((uint)Math.Round(target * 10))) { AddStep("验证功率设置失败（" + target.ToString("F1") + " dBm），跳过该点", "err"); continue; }
                // ④ 开场（原厂码 0x17）→ 延时 → ⑤ 测量 → ⑥ 关场（0x18）
                if (!ReaderCwOem(true))
                {
                    // 开场失败：场未开测到的是噪底，数据无意义——跳过该点（不计入本轮结果）
                    AddStep("验证开场失败（" + target.ToString("F1") + " dBm），跳过该点", "err");
                    continue;
                }
                lock (_lock) { _progress["cwOn"] = true; }
                await Task.Delay(settle, ct).ContinueWith(x => { });
                // 等待延时吞掉了取消异常：这里补检，中止时不再继续测量
                if (ct.IsCancellationRequested)
                {
                    ReaderCwOem(false);
                    lock (_lock) { _progress["cwOn"] = false; }
                    break;
                }
                double? measuredOpt;
                if (_meter is InstrumentSimulator sim) sim.LastTarget = target;
                try { measuredOpt = MeasureOnce(); }
                catch (Exception mex)
                {
                    // 测量失败绝不能以目标值顶替实测（误差恒 0 会造成假 PASS 放行不良品）：
                    // 记为无读数的失败点（measured/err=null），最终结论必然 FAIL
                    _log.Push("meter", "-", "-", "验证点测量失败: " + mex.Message);
                    measuredOpt = null;
                }
                ReaderCwOem(false);
                lock (_lock) { _progress["cwOn"] = false; }
                if (!measuredOpt.HasValue)
                {
                    lock (_lock) _calibTestPoints.Add(new JObject
                    {
                        ["round"] = round,
                        ["freq"] = freq, ["target"] = target,
                        ["measured"] = null, ["err"] = null,
                        ["pass"] = false,
                        ["mode"] = "power-cmd"   // 功率指令方式（0x0114 走 OEM 表），区别于旧写寄存器方式
                    });
                    AddStep("验证 " + freq.ToString(CultureInfo.InvariantCulture) + "MHz 通道" + antCh + " " + target.ToString("F1") +
                        " dBm：功率计测量失败，判不通过 ✗", "err");
                    continue;
                }
                double measured = measuredOpt.Value;
                double err = measured - target;
                bool pass = err >= eMin && err <= eMax;
                lock (_lock) _calibTestPoints.Add(new JObject
                {
                    ["round"] = round,
                    ["freq"] = freq, ["target"] = target,
                    ["measured"] = Math.Round(measured * 100) / 100,
                    ["err"] = Math.Round(err * 100) / 100,
                    ["pass"] = pass,
                    ["mode"] = "power-cmd"   // 功率指令方式（0x0114 走 OEM 表），区别于旧写寄存器方式
                });
                AddStep("验证 " + freq.ToString(CultureInfo.InvariantCulture) + "MHz 通道" + antCh + " " + target.ToString("F1") + " dBm：" +
                    measured.ToString("F2") + " dBm，误差 " + (err >= 0 ? "+" : "") + err.ToString("F2") + " dB" + (pass ? " ✓" : " ✗"),
                    pass ? "done" : "err");
            }
        }

        /// <summary>校准验证状态（界面绘图/进度/结论）</summary>
        /// <summary>单点固化 OEM（地址 = BaseAddr + dBm×AddrStep，字段序 0x0C44/0x0D44/0x0C46/0x0C45）。
        /// 校准与验证重校准共用。返回是否写入成功（未启用保存时返回 true 且不写）。</summary>
        private bool WriteOemForPoint(JObject cfg, double target, (uint s, uint l, uint r, uint f) vals)
        {
            if (!(bool)cfg["oem"]["saveEnable"] || target < 0 || target > 36) return true;
            int dbm = (int)Math.Round(target);
            lock (_lock) _oemStore[dbm] = new JObject { ["reg44"] = (long)vals.s, ["reg45"] = (long)vals.l, ["reg46"] = (long)vals.r, ["fir"] = (long)vals.f };
            int baseAddr = (int)((long)cfg["oem"]["baseAddr"]) + dbm * (int)cfg["oem"]["addrStep"];
            // 字段顺序按 ini [OEM] FieldOrder（4 个寄存器地址，逗号分隔）决定；
            // 地址 → 值：0x0C44=SCDAC 0x0D44=FIR 0x0C46=RES 0x0C45=LPF
            int[] order = ParseFieldOrder((string)cfg["oem"]["fields"]);
            bool oemOk = true;
            for (int i = 0; i < 4; i++)
            {
                uint v;
                switch (order[i])
                {
                    case 0x0C44: v = vals.s; break;
                    case 0x0D44: v = vals.f; break;
                    case 0x0C46: v = vals.r; break;
                    case 0x0C45: v = vals.l; break;
                    default:
                        _log.Push("system", "-", "-", "OEM 字段顺序含未知寄存器地址 0x" + order[i].ToString("X4") + "，该字段跳过");
                        oemOk = false;
                        continue;
                }
                oemOk &= ReaderOemWrite(baseAddr + i, v);
            }
            AddStep(oemOk ? "已固化 OEM（dBm=" + dbm + " @ 0x" + baseAddr.ToString("X4") + "，字段序 " +
                    string.Join("/", order.Select(a => "0x" + a.ToString("X4"))) + "）" : "OEM 固化失败（dBm=" + dbm + "）",
                oemOk ? "done" : "err");
            return oemOk;
        }

        /// <summary>[OEM] FieldOrder 解析：4 个寄存器地址（0x 十六进制，逗号/分号分隔）；
        /// 非法或数量不为 4 时回退默认顺序 0x0C44,0x0D44,0x0C46,0x0C45</summary>
        private static int[] ParseFieldOrder(string s)
        {
            var def = new[] { 0x0C44, 0x0D44, 0x0C46, 0x0C45 };
            if (string.IsNullOrWhiteSpace(s)) return def;
            var list = new List<int>();
            foreach (var part in s.Split(',', ';'))
            {
                var t = part.Trim();
                if (t.StartsWith("0x", StringComparison.OrdinalIgnoreCase)) t = t.Substring(2);
                if (t.Length == 0) continue;
                if (int.TryParse(t, NumberStyles.HexNumber, CultureInfo.InvariantCulture, out int v)) list.Add(v);
            }
            return list.Count == 4 ? list.ToArray() : def;
        }

        /// <summary>校准验证是否运行中（自动或手动）：校准/单步/扫描入口据此互斥</summary>
        public bool CalibTestRunning => _calibTestRunning;
        /// <summary>自动校准是否运行中（手动调试等互斥用）</summary>
        public bool CalibRunning => _calibRunning;
        /// <summary>功率扫描是否运行中（手动调试等互斥用）</summary>
        public bool ScanRunning => _scanRunning;

        public JObject CalibTestStatus()
        {
            lock (_lock)
            {
                return new JObject
                {
                    ["running"] = _calibTestRunning,
                    ["paused"] = _calibTestPaused,
                    ["done"] = _calibTestDone,
                    ["round"] = _calibTestRound,
                    ["totalRounds"] = _calibTestTotalRounds,
                    ["verdict"] = _calibTestVerdict,
                    ["aborted"] = _calibTestAborted,
                    ["points"] = new JArray(_calibTestPoints.Select(x => x.DeepClone())),
                    ["rounds"] = new JArray(_calibTestRounds.Select(x => x.DeepClone())),
                    ["enabled"] = Config["calibTest"] != null && (bool)Config["calibTest"]["enable"],
                    ["errMin"] = Config["calibTest"] == null ? -0.1 : (double)Config["calibTest"]["errMin"],
                    ["errMax"] = Config["calibTest"] == null ? 0.7 : (double)Config["calibTest"]["errMax"],
                    ["calibAgain"] = Config["calibTest"] != null && (bool)Config["calibTest"]["calibAgain"]
                };
            }
        }

        private void AddStep(string text, string cls = "")
        {
            lock (_lock)
            {
                var arr = (JArray)_progress["steps"];
                arr.Insert(0, new JObject { ["text"] = text, ["cls"] = cls });
                while (arr.Count > 60) arr.RemoveAt(arr.Count - 1);
            }
        }

        public void PauseCalibration()
        {
            if (!_calibRunning) return;
            _pauseGate.Reset();
            lock (_lock) _progress["paused"] = true;
        }
        public void ResumeCalibration()
        {
            if (!_calibRunning) return;
            _pauseGate.Set();
            lock (_lock) _progress["paused"] = false;
        }
        public void AbortCalibration()
        {
            if (!_calibRunning) return;
            try { _cts?.Cancel(); } catch { }
            try { _reader?.Interrupt(); } catch { }
            _pauseGate.Set();
            _calibRunning = false;
            lock (_lock)
            {
                _progress["running"] = false; _progress["paused"] = false;
                // 校准中止会连带取消自动验证（共用 _cts）：同步标记验证中止，报告回退为校准结果。
                // 无论验证是否已启动都置位——若取消恰好落在「校准循环结束→验证启动」之间，
                // 验证被跳过且 done 永不置位，等待验证完成沿的前端（极简页）会永久卡住
                if (!_calibTestDone) _calibTestAborted = true;
            }
        }

        /* ---------------- 单步校准状态机 ----------------
           把自动校准流程拆成离散步骤，每点一次 Step() 推进一步。
           步骤序列：
             SeedAnchor（校准启动时一次：写标定寄存器→开CW→等待→测锚点→关场）
             LockFreq -> CalcInit -> [WriteRegs -> CWOn -> WaitSettle -> Measure -> CWOff -> Judge
               -> (达标) NextPoint
               -> (不达标 & 未达上限) Recalc -> 回到 WriteRegs
               -> (不达标 & 达上限) NextPoint]
           NextPoint 后若还有点则回到 LockFreq，否则 Done。 */
        public enum StepPhase { Idle, SeedAnchor, LockFreq, TableAnchor, CalcInit, WriteRegs, CWOn, WaitSettle, Measure, CWOff, Judge, Recalc, NextPoint, Done }
        private bool _stepActive;
        private List<(double freq, double target)> _stepPoints;
        private int _stepIdx;
        private StepPhase _stepPhase;
        private (int s, int l, int r, int f) _stepCombo;
        private (uint s, uint l, uint r, uint f) _stepVals;
        private double _stepMeasured;
        private double _stepErr;
        private bool _stepOk;
        private int _stepIter;
        private (int s, int l, int r, int f) _stepLastCombo = (3, 3, 0, FIR_DEFAULT_CODE); // 逐点递进起点（首点=标定种子组合）
        private (int s, int l, int r, int f) _stepPrevCombo; private double _stepPrevMeasured; private bool _stepHasPrev; // RES 斜率自适应样本
        private JObject _stepProgress;
        private double _stepAnchoredFreq = -1;   // 单步模式已锚定频率
        private string _stepSource = "-";        // 单步模式当前功率点的收敛来源标签（table/cache/interp/legacy）

        public bool StepActive => _stepActive;

        /// <summary>启动单步校准：初始化功率点列表，停在第一步之前（需点 Step 执行 LockFreq）</summary>
        public JObject StartStepCalibration()
        {
            lock (_lock)
            {
                if (_calibRunning || _stepActive) return new JObject { ["started"] = false };
                var cfg = Config;
                _stepPoints = BuildPointList(cfg);
                if (_stepPoints.Count == 0) return new JObject { ["started"] = false, ["error"] = "无校准点" };
                _stepActive = true;
                _stepIdx = 0;
                _stepPhase = StepPhase.Idle;
                _stepIter = 0;
                lock (_lock) _measCache.Clear(); // 新一轮单步校准重新积累测量缓存
                _resStepDbX10 = -RES_STEP_UP_X10; // RES 实测斜率重新学习
                _stepHasPrev = false;
                _stepAnchoredFreq = -1;   // 新一轮重新锚定
                _stepSource = "-";
                {
                    // 单步起点：ini 种子组合（与自动校准"第一点从标定值出发"一致）
                    var sd = cfg["seed"];
                    _stepLastCombo = (GetBits((uint)(int)sd["scdac"], 9, 8), GetBits((uint)(int)sd["lpf"], 5, 4),
                        GetBits((uint)(int)sd["res"], 7, 4), GetBits((uint)(int)sd["fir"], 6, 0));
                }
                _stepProgress = new JObject
                {
                    ["active"] = true, ["done"] = false,
                    ["currentPoint"] = 1, ["totalPoints"] = _stepPoints.Count,
                    ["freq"] = _stepPoints[0].freq,
                    ["target"] = Math.Round((_stepPoints[0].target + (cfg["powerOffsetDb"] != null ? (double)cfg["powerOffsetDb"] : 0d)) * 100) / 100,
                    ["measured"] = null, ["err"] = null, ["ok"] = null,
                    ["iter"] = 0, ["phase"] = "Idle",
                    ["nextAction"] = "标定锚点（写标定寄存器 + 实测锚点功率）",
                    ["steps"] = new JArray(), ["regs"] = new JObject { ["scdac"] = 0, ["lpf"] = 0, ["res"] = 0, ["fir"] = 0x44 }
                };
                _log.Push("system", "-", "-", "单步校准就绪：共 " + _stepPoints.Count + " 个功率点，点击单步执行开始");
                return new JObject { ["started"] = true };
            }
        }

        private void StepAddLog(string text, string cls = "")
        {
            var arr = (JArray)_stepProgress["steps"];
            arr.Insert(0, new JObject { ["text"] = text, ["cls"] = cls });
            while (arr.Count > 80) arr.RemoveAt(arr.Count - 1);
        }

        private void StepSetPhase(StepPhase ph, string nextAction)
        {
            _stepPhase = ph;
            _stepProgress["phase"] = ph.ToString();
            _stepProgress["nextAction"] = nextAction;
        }

        /// <summary>执行一步。返回更新后的单步状态。每次只推进一个阶段。</summary>
        public JObject StepNext()
        {
            lock (_lock)
            {
                if (!_stepActive) return GetStepStatus();
                var cfg = Config;
                double errMin = (double)cfg["errMin"], errMax = (double)cfg["errMax"];
                int maxIter = (int)cfg["maxIterations"];
                int settle = Math.Max(0, (int)cfg["cwSettleMs"]);
                int cool = Math.Max(0, (int)cfg["coolDownMs"]);
                LoadFirRange(); // FIR 窗口（与自动校准同源）
                var pt = _stepPoints[_stepIdx];
                // 单步校准逼近目标 = 档位 + 基线偏移 K（OEM 固化档位与记录 target 保持原始档位）
                double kS = cfg["powerOffsetDb"] != null ? (double)cfg["powerOffsetDb"] : 0d;
                double tgt = Math.Round((pt.target + kS) * 100) / 100;

                switch (_stepPhase)
                {
                    case StepPhase.Idle:
                    case StepPhase.SeedAnchor:
                        {
                            double p0; int offset; string fail;
                            bool ok = MeasureSeedAnchor(cfg, _stepPoints.Count > 0 ? _stepPoints[0].freq : 0, out p0, out offset, out fail);
                            if (fail != null)
                            {
                                StepAddLog(fail, "err");
                                _stepActive = false;
                                _stepProgress["done"] = true; _stepProgress["active"] = false;
                                StepSetPhase(StepPhase.Done, "发射异常，已终止");
                                break;
                            }
                            StepAddLog(ok
                                ? "标定锚点实测 " + p0.ToString("F2") + " dBm（发射校验通过，起点=标定组合）"
                                : "标定锚点未测成，起点取 ini 种子组合", ok ? "done" : "err");
                            StepSetPhase(StepPhase.LockFreq, "锁频（锁定频率 + 功率计切频）");
                            break;
                        }
                    case StepPhase.LockFreq:
                        {
                            StepAddLog("[" + pt.freq.ToString(CultureInfo.InvariantCulture) + "MHz] 档位 " + pt.target.ToString("F1") + " dBm" +
                                (Math.Abs(kS) > 1e-9 ? " → 校准目标 " + tgt.ToString("F1") + " dBm（K=" + (kS >= 0 ? "+" : "") + kS.ToString("0.##") + "）" : " 目标 " + tgt.ToString("F1") + " dBm"), "");
                            int freqKhz = (int)Math.Round(pt.freq * 1000);
                            lock (_lock) { _lastFreqKhz = freqKhz; _lastSetFreqKhz = 0; }
                            if (!ReaderLockFreq(freqKhz))
                            {
                                StepAddLog("锁频失败", "err");
                                _log.Push("system", "-", "-", "单步校准锁频失败");
                                _stepActive = false;
                                _stepProgress["done"] = true; _stepProgress["active"] = false;
                                StepSetPhase(StepPhase.Done, "锁频失败，已终止");
                                break;
                            }
                            try { _meter.SetFrequency(pt.freq * 1000000.0); _lastSetFreqKhz = freqKhz; }
                            catch (Exception ex) { _log.Push("meter", "-", "-", "设置测量频率失败: " + ex.Message); }
                            _stepIter = 0;
                            ReadRegBase(); // 锁频可能复位寄存器，回读刷新读-改-写基底
                            StepAddLog("已锁频 " + freqKhz + " kHz，功率计切频", "done");
                            // 频率变化时先做表锚定（2 点实测拟合 Δ(P)，同频不重复）
                            var apS = ReadAlgoParams(cfg);
                            if (apS.AnchorEnable && Math.Abs(_stepAnchoredFreq - pt.freq) > 0.001)
                                StepSetPhase(StepPhase.TableAnchor, "表锚定（低/高功率各实测 1 点，拟合表偏移）");
                            else
                                StepSetPhase(StepPhase.CalcInit, "查表选档（缓存优先，无表则继承）");
                            break;
                        }
                    case StepPhase.TableAnchor:
                        {
                            // 单步模式的表锚定：同步执行 2 点测量循环（时序与自动校准一致）
                            var apA = ReadAlgoParams(cfg);
                            try
                            {
                                AnchorTableSync(cfg, pt.freq, apA);
                                _stepAnchoredFreq = pt.freq;
                            }
                            catch (Exception ex)
                            {
                                StepAddLog("表锚定失败: " + ex.Message, "err");
                            }
                            StepSetPhase(StepPhase.CalcInit, "查表选档（缓存优先，无表则继承）");
                            break;
                        }
                    case StepPhase.CalcInit:
                        {
                            // 选档（T0）：①缓存带内命中 ②表孔径选档（锚定修正后）③继承上一点/种子
                            var apC = ReadAlgoParams(cfg);
                            var table = _tableProvider?.Invoke();
                            var cached = NearestCachedCombo(pt.freq, tgt, errMin, errMax, out double cachedM);
                            SweepTable.Row? sel = null; double pred = 0;
                            if (!cached.HasValue && table != null && table.Count > 0)
                                sel = table.SelectAperture(pt.freq, tgt, _anchorA, _anchorB, apC.FirCenter, apC.FirRadius, errMin, errMax, out pred);
                            if (cached.HasValue)
                            {
                                _stepCombo = cached.Value;
                                _stepSource = "cache";
                                StepAddLog("选档：缓存命中（曾实测 " + cachedM.ToString("F2") + " dBm）SCDAC=" + _stepCombo.s + " LPF=" + _stepCombo.l + " RES=" + _stepCombo.r + " FIR=0x" + _stepCombo.f.ToString("X2"), "run");
                            }
                            else if (sel.HasValue)
                            {
                                var r0 = sel.Value;
                                _stepCombo = (r0.S, r0.L, r0.R, r0.F);
                                _stepSource = "table";
                                StepAddLog("选档：查表 SCDAC=" + _stepCombo.s + " LPF=" + _stepCombo.l + " RES=" + _stepCombo.r + " FIR=0x" + _stepCombo.f.ToString("X2") +
                                    "（表预测 " + pred.ToString("F2") + " dBm，锚定修正后）", "run");
                            }
                            else
                            {
                                _stepCombo = _stepLastCombo;
                                _stepSource = "inherit";
                                StepAddLog(table == null || table.Count == 0 ? "选档：无表，继承上一点/种子组合" : "选档：表孔径内无候选，继承上一点组合", "err");
                            }
                            _stepVals = ComboToValues(_regBase, _stepCombo);
                            _stepHasPrev = false;
                            _stepProgress["regs"] = new JObject { ["scdac"] = (long)_stepVals.s, ["lpf"] = (long)_stepVals.l, ["res"] = (long)_stepVals.r, ["fir"] = (long)_stepVals.f };
                            StepSetPhase(StepPhase.WriteRegs, "写入 4 个功率寄存器");
                            break;
                        }
                    case StepPhase.CWOn:
                        {
                            if (!ReaderSetCW(true))
                            {
                                StepAddLog("开场失败", "err");
                                _stepActive = false;
                                _stepProgress["done"] = true; _stepProgress["active"] = false;
                                StepSetPhase(StepPhase.Done, "开场失败，已终止");
                                break;
                            }
                            _progress["cwOn"] = true;
                            StepAddLog("CW 已开场（0xF000=0x0A）", "done");
                            StepSetPhase(StepPhase.WaitSettle, "等待场建立 " + settle + " ms");
                            break;
                        }
                    case StepPhase.WriteRegs:
                        {
                            _stepIter++;
                            lock (_lock) { _scdac = _stepVals.s; _lpf = _stepVals.l; _res = _stepVals.r; _fir = _stepVals.f; }
                            SyncSimMeter((uint)_stepCombo.s, (uint)_stepCombo.l, (uint)_stepCombo.r, (uint)_stepCombo.f);
                            _stepProgress["regs"] = new JObject { ["scdac"] = (long)_stepVals.s, ["lpf"] = (long)_stepVals.l, ["res"] = (long)_stepVals.r, ["fir"] = (long)_stepVals.f };
                            _stepProgress["iter"] = _stepIter;
                            bool ok = WritePowerRegs(_stepVals.s, _stepVals.l, _stepVals.r, _stepVals.f);
                            if (!ok)
                            {
                                StepAddLog("寄存器写入失败", "err");
                                _stepActive = false;
                                _progress["cwOn"] = false;
                                _stepProgress["done"] = true; _stepProgress["active"] = false;
                                StepSetPhase(StepPhase.Done, "写入失败，已终止");
                                break;
                            }
                            StepAddLog("已写入 SCDAC=" + _stepCombo.s + " LPF=" + _stepCombo.l + " RES=" + _stepCombo.r + " FIR=0x" + _stepCombo.f.ToString("X2") + "（第" + _stepIter + "次）", "run");
                            StepSetPhase(StepPhase.CWOn, "开场 CW");
                            break;
                        }
                    case StepPhase.WaitSettle:
                        {
                            // 单步模式：延时是同步的（用户已主动单步，不再异步等待）
                            if (settle > 0) System.Threading.Thread.Sleep(settle);
                            StepAddLog("已等待 " + settle + " ms（CW 场建立）", "run");
                            StepSetPhase(StepPhase.Measure, "功率计测量");
                            break;
                        }
                    case StepPhase.Measure:
                        {
                            _stepMeasured = MeasureOnce();
                            _stepProgress["measured"] = Math.Round(_stepMeasured * 100) / 100;
                            StepAddLog("实测 " + _stepMeasured.ToString("F2") + " dBm", "run");
                            RecordMeas(pt.freq, _stepMeasured, _stepCombo); // 实测入缓存
                            UpdateTableCompensation(pt.freq, _stepCombo, _stepMeasured, true, ReadAlgoParams(cfg).RtCompEnable);   // 实时补偿（单步同样生效）
                            if (_stepHasPrev) UpdateResSlope(_stepPrevCombo, _stepCombo, _stepPrevMeasured, _stepMeasured); // 斜率自适应
                            _stepPrevCombo = _stepCombo; _stepPrevMeasured = _stepMeasured; _stepHasPrev = true;
                            StepSetPhase(StepPhase.CWOff, "关场（测量结束）");
                            break;
                        }
                    case StepPhase.CWOff:
                        {
                            ReaderSetCW(false);
                            _progress["cwOn"] = false;
                            StepAddLog("测量结束，CW 已关场", "run");
                            StepSetPhase(StepPhase.Judge, "判断误差是否达标");
                            break;
                        }
                    case StepPhase.Judge:
                        {
                            _stepErr = _stepMeasured - tgt;
                            _stepOk = _stepErr >= errMin && _stepErr <= errMax;
                            _stepProgress["err"] = Math.Round(_stepErr * 100) / 100;
                            _stepProgress["ok"] = _stepOk;
                            StepAddLog("误差 " + (_stepErr >= 0 ? "+" : "") + _stepErr.ToString("F2") + " dB" + (_stepOk ? " ✓ 达标" : " ✗ 未达标"), _stepOk ? "done" : "err");
                            if (_stepOk)
                            {
                                // 记录该点结果
                                lock (_lock) _calibPoints.Add(new JObject
                                {
                                    ["freq"] = pt.freq, ["target"] = pt.target, ["effTarget"] = tgt,
                                    ["measured"] = Math.Round(_stepMeasured * 100) / 100,
                                    ["err"] = Math.Round(_stepErr * 100) / 100,
                                    ["scdac"] = (long)_stepVals.s, ["lpf"] = (long)_stepVals.l, ["res"] = (long)_stepVals.r, ["fir"] = (long)_stepVals.f,
                                    ["pass"] = true, ["iterations"] = _stepIter, ["source"] = _stepSource
                                });
                                StepSetPhase(StepPhase.NextPoint, "冷却后进入下一个功率点");
                            }
                            else if (_stepIter >= maxIter)
                            {
                                StepAddLog("已达最大迭代次数 " + maxIter + "，该点失败", "err");
                                lock (_lock) _calibPoints.Add(new JObject
                                {
                                    ["freq"] = pt.freq, ["target"] = pt.target, ["effTarget"] = tgt,
                                    ["measured"] = Math.Round(_stepMeasured * 100) / 100,
                                    ["err"] = Math.Round(_stepErr * 100) / 100,
                                    ["scdac"] = (long)_stepVals.s, ["lpf"] = (long)_stepVals.l, ["res"] = (long)_stepVals.r, ["fir"] = (long)_stepVals.f,
                                    ["pass"] = false, ["iterations"] = _stepIter, ["source"] = _stepSource + "/fail"
                                });
                                StepSetPhase(StepPhase.NextPoint, "冷却后进入下一个功率点（未达标，记为失败）");
                            }
                            else
                            {
                                StepSetPhase(StepPhase.Recalc, "闭环修正 + 重算组合");
                            }
                            break;
                        }
                    case StepPhase.Recalc:
                        {
                            // 精调决策：优先 FIR 插值（表局部实测斜率/最近两次实测斜率），不可行再回退两阶段算法
                            var apR = ReadAlgoParams(cfg);
                            var table = _tableProvider?.Invoke();
                            double need = tgt - _stepMeasured;
                            double slope = double.NaN;
                            if (_stepHasPrev && _stepPrevCombo.s == _stepCombo.s && _stepPrevCombo.l == _stepCombo.l &&
                                _stepPrevCombo.r == _stepCombo.r && Math.Abs(_stepCombo.f - _stepPrevCombo.f) > 0)
                                slope = (_stepMeasured - _stepPrevMeasured) / (_stepCombo.f - _stepPrevCombo.f);   // 最近两次同组实测斜率
                            if (double.IsNaN(slope) && table != null)
                                slope = table.FirSlopeNear(pt.freq, _stepCombo.s, _stepCombo.l, _stepCombo.r, _stepCombo.f);
                            if (!double.IsNaN(slope) && Math.Abs(slope) >= 0.005)
                            {
                                int fNew = _stepCombo.f + (int)Math.Round(need / slope);
                                int fClamped = Math.Max(apR.FirLo, Math.Min(apR.FirHi, fNew));
                                if (fClamped != _stepCombo.f)
                                {
                                    _stepCombo = (_stepCombo.s, _stepCombo.l, _stepCombo.r, fClamped);
                                    _stepVals = ComboToValues(_regBase, _stepCombo);
                                    if (_stepSource == "table" || _stepSource == "inherit") _stepSource = "interp";
                                    StepAddLog("FIR 插值 → 0x" + fClamped.ToString("X2") + "（需 " + (need >= 0 ? "+" : "") + need.ToString("F2") +
                                        " dB，斜率 " + slope.ToString("F3") + " dB/码）", "run");
                                    StepSetPhase(StepPhase.WriteRegs, "写入插值后的 FIR 码（第" + (_stepIter + 1) + "次）");
                                    break;
                                }
                                StepAddLog("插值残差不足一码（0x" + _stepCombo.f.ToString("X2") + " 即最接近），转两阶段判断", "run");
                            }
                            else
                            {
                                StepAddLog(double.IsNaN(slope) ? "无可用 FIR 斜率，转两阶段算法" : "FIR 斜率≈0（饱和平台），转两阶段算法", "err");
                            }
                            // 回退：两阶段逼近（Phase A 纯 FIR / Phase B 回中+模拟换档）
                            var next = StepToward(_stepCombo, (int)Math.Round(need * 10), _resStepDbX10, _firMin, _firMax);
                            if (next == _stepCombo)
                            {
                                // 无可调手段：按失败记录本点并进入下一功率点（取当前最接近组合）
                                StepAddLog("已无可调手段（寄存器达边界/FIR 范围用尽），取当前最接近组合，该点失败", "err");
                                lock (_lock) _calibPoints.Add(new JObject
                                {
                                    ["freq"] = pt.freq, ["target"] = pt.target, ["effTarget"] = tgt,
                                    ["measured"] = Math.Round(_stepMeasured * 100) / 100,
                                    ["err"] = Math.Round(_stepErr * 100) / 100,
                                    ["scdac"] = (long)_stepVals.s, ["lpf"] = (long)_stepVals.l, ["res"] = (long)_stepVals.r, ["fir"] = (long)_stepVals.f,
                                    ["pass"] = false, ["iterations"] = _stepIter, ["source"] = _stepSource + "/fail"
                                });
                                _stepLastCombo = _stepCombo;
                                StepSetPhase(StepPhase.NextPoint, "无可调手段，进入下一功率点");
                                break;
                            }
                            _stepCombo = next;
                            _stepSource = "legacy";
                            _stepVals = ComboToValues(_regBase, _stepCombo);
                            StepAddLog("两阶段调整 → RES=" + _stepCombo.r + " LPF=" + _stepCombo.l + " SCDAC=" + _stepCombo.s + " FIR=0x" + _stepCombo.f.ToString("X2"), "run");
                            StepSetPhase(StepPhase.WriteRegs, "写入新的寄存器值（第" + (_stepIter + 1) + "次）");
                            break;
                        }
                    case StepPhase.NextPoint:
                        {
                            // 关场冷却（场已在测量后关闭）
                            if (cool > 0) System.Threading.Thread.Sleep(cool);
                            StepAddLog("冷却 " + cool + " ms", "run");
                            _stepLastCombo = _stepCombo; // 逐点递进：下一功率点从本点最终组合继续
                            // 逐点固化 OEM（该点完成即写，防中断丢失；字段序遵循 [OEM] FieldOrder）
                            WriteOemForPoint(cfg, pt.target, _stepVals);
                            StepAddLog("[" + pt.freq.ToString(CultureInfo.InvariantCulture) + "MHz] " + pt.target.ToString("F1") + " dBm " + (_stepOk ? "通过" : "失败"), _stepOk ? "done" : "err");
                            _stepIdx++;
                            if (_stepIdx >= _stepPoints.Count)
                            {
                                _stepActive = false;
                                _stepProgress["done"] = true; _stepProgress["active"] = false;
                                StepSetPhase(StepPhase.Done, "全部功率点完成");
                                _log.Push("system", "-", "-", "单步校准全部完成");
                                // 全部完成：复位模组使 OEM 新表生效 → 延时 1s → 置标志（界面弹窗"模组已复位"）
                                if ((bool)cfg["oem"]["saveEnable"])
                                {
                                    StepAddLog("校准完成 → 复位模组…", "run");
                                    ReaderReset();
                                    System.Threading.Thread.Sleep(1000); // 单步为同步执行
                                    _stepProgress["moduleReset"] = true;
                                    StepAddLog("模组已复位", "done");
                                    _log.Push("system", "-", "-", "模组已复位（单步校准 OEM 逐点固化后）");
                                }
                            }
                            else
                            {
                                var next = _stepPoints[_stepIdx];
                                double nextEff = Math.Round((next.target + kS) * 100) / 100;
                                _stepProgress["currentPoint"] = _stepIdx + 1;
                                _stepProgress["freq"] = next.freq;
                                _stepProgress["target"] = nextEff;
                                _stepProgress["measured"] = null; _stepProgress["err"] = null; _stepProgress["ok"] = null;
                                _stepProgress["iter"] = 0;
                                StepAddLog("--- 下一功率点：" + next.freq.ToString(CultureInfo.InvariantCulture) + "MHz / 档位 " + next.target.ToString("F1") +
                                    (Math.Abs(kS) > 1e-9 ? "（校准目标 " + nextEff.ToString("F1") + "）" : "") + " dBm ---", "");
                                StepSetPhase(StepPhase.LockFreq, "锁频（下一个功率点）");
                            }
                            break;
                        }
                    case StepPhase.Done:
                        break;
                }
                return GetStepStatus();
            }
        }

        /// <summary>重置单步校准（中止并清空状态）</summary>
        public void ResetStepCalibration()
        {
            lock (_lock)
            {
                if (_stepActive && _progress["cwOn"] != null && (bool)_progress["cwOn"])
                {
                    try { ReaderSetCW(false); } catch { }
                    _progress["cwOn"] = false;
                }
                _stepActive = false;
                _stepPhase = StepPhase.Idle;
                _stepProgress = null;
                _log.Push("system", "-", "-", "单步校准已重置");
            }
        }

        public JObject GetStepStatus()
        {
            lock (_lock)
            {
                if (_stepProgress == null)
                    return new JObject { ["active"] = false, ["done"] = false, ["phase"] = "Idle", ["nextAction"] = "未启动" };
                var p = (JObject)_stepProgress.DeepClone();
                p["regs"] = new JObject { ["scdac"] = _scdac, ["lpf"] = _lpf, ["res"] = _res, ["fir"] = _fir };
                return p;
            }
        }

        public JObject GetProgress()
        {
            lock (_lock)
            {
                var p = (JObject)_progress.DeepClone();
                p["regs"] = new JObject { ["scdac"] = _scdac, ["lpf"] = _lpf, ["res"] = _res, ["fir"] = _fir };
                return p;
            }
        }

        /* ---------------- 功率扫描 ----------------
           快速扫描各功率档的输出功率：锁频一次 → 从 PwrMax 到 PwrMin 逐档
           「递进推算组合 → 写寄存器(46→45→44→D44) → 开场(0xF000=0x0A) → 等待 → 测量 → 关场(0x18)」。
           每档组合由上一档实测残差经两阶段算法推算（不迭代判定），同时学习 RES 实测斜率；
           结果供前端以表格/图表展示"设定功率 ↔ 实际输出"对应关系。 */
        private volatile bool _scanRunning;
        private CancellationTokenSource _scanCts;
        private readonly List<JObject> _scanPoints = new List<JObject>();

        public JObject ScanStatus()
        {
            lock (_lock)
            {
                return new JObject
                {
                    ["running"] = _scanRunning,
                    ["count"] = _scanPoints.Count,
                    ["points"] = new JArray(_scanPoints.ToList())
                };
            }
        }

        public bool StartScan(double freqMhz, double pwrMin, double pwrMax, double step)
        {
            lock (_lock)
            {
                if (_scanRunning || _calibRunning || _stepActive || _calibTestRunning) return false;
                _scanRunning = true;
                _scanCts = new CancellationTokenSource();
                _scanPoints.Clear();
                _resStepDbX10 = -RES_STEP_UP_X10; // 斜率从模型初值重新学习
                LoadFirRange();
            }
            Task.Run(() => RunScan(freqMhz, pwrMin, pwrMax, step, _scanCts.Token));
            return true;
        }

        public void StopScan()
        {
            try { _scanCts?.Cancel(); } catch { }
        }

        private async Task RunScan(double freqMhz, double pwrMin, double pwrMax, double step, CancellationToken ct)
        {
            try
            {
                var cfg = Config;
                int cwSettle = Math.Max(0, (int)cfg["cwSettleMs"]);
                int freqKhz = (int)Math.Round(freqMhz * 1000);
                _log.Push("system", "-", "-", "功率扫描开始：" + freqMhz.ToString(CultureInfo.InvariantCulture) + "MHz，" +
                    pwrMax.ToString("0.#") + "→" + pwrMin.ToString("0.#") + " dBm，步进 " + step.ToString("0.##"));
                if (!ReaderLockFreq(freqKhz))
                {
                    _log.Push("system", "-", "-", "扫描锁频失败，终止");
                    return;
                }
                lock (_lock) { _lastFreqKhz = freqKhz; _lastSetFreqKhz = 0; }
                try { _meter.SetFrequency(freqKhz * 1000.0); _lastSetFreqKhz = freqKhz; }
                catch (Exception ex) { _log.Push("meter", "-", "-", "扫描设置测量频率失败: " + ex.Message); }
                ReadRegBase();
                // 起点组合：ini 标定种子（≥30dBm 基准），从大到小递进
                var sd = cfg["seed"];
                var combo = (s: GetBits((uint)(int)sd["scdac"], 9, 8), l: GetBits((uint)(int)sd["lpf"], 5, 4),
                    r: GetBits((uint)(int)sd["res"], 7, 4), f: GetBits((uint)(int)sd["fir"], 6, 0));
                var vals = ComboToValues(_regBase, combo);
                var prevCombo = combo; double prevMeasured = 0; bool hasPrev = false;

                for (double target = pwrMax; target >= pwrMin - 1e-9; target -= step)
                {
                    if (ct.IsCancellationRequested) break;
                    target = Math.Round(target * 100) / 100;
                    // 与校准相同序列：写寄存器 → 开场 → 等待 → 测量 → 关场
                    lock (_lock) { _scdac = vals.s; _lpf = vals.l; _res = vals.r; _fir = vals.f; }
                    SyncSimMeter((uint)combo.s, (uint)combo.l, (uint)combo.r, (uint)combo.f);
                    if (!WritePowerRegs(vals.s, vals.l, vals.r, vals.f))
                    {
                        _log.Push("system", "-", "-", "扫描寄存器写入失败，终止");
                        break;
                    }
                    if (!ReaderSetCW(true))
                    {
                        _log.Push("system", "-", "-", "扫描开场失败，终止");
                        break;
                    }
                    lock (_lock) { _progress["cwOn"] = true; }
                    await Task.Delay(cwSettle, ct).ContinueWith(t => { });
                    double m;
                    try { m = MeasureOnce(); }
                    catch (Exception ex)
                    {
                        _log.Push("meter", "-", "-", "扫描测量失败，终止: " + ex.Message);
                        ReaderSetCW(false);
                        lock (_lock) { _progress["cwOn"] = false; }
                        break;
                    }
                    ReaderSetCW(false);
                    lock (_lock) { _progress["cwOn"] = false; }
                    if (hasPrev) UpdateResSlope(prevCombo, combo, prevMeasured, m);
                    RecordMeas(freqMhz, m, combo);
                    lock (_lock) _scanPoints.Add(new JObject
                    {
                        ["target"] = target,
                        ["scdac"] = (long)vals.s, ["lpf"] = (long)vals.l, ["res"] = (long)vals.r, ["fir"] = (long)vals.f,
                        ["measured"] = Math.Round(m * 100) / 100,
                        ["err"] = Math.Round((m - target) * 100) / 100
                    });
                    prevCombo = combo; prevMeasured = m; hasPrev = true;
                    // 下一档组合：按本档实测与下一目标之差递进一步（快速，不迭代判定）
                    double nextTarget = Math.Round((target - step) * 100) / 100;
                    if (nextTarget >= pwrMin - 1e-9)
                    {
                        var next = StepToward(combo, (int)Math.Round((nextTarget - m) * 10), _resStepDbX10, _firMin, _firMax);
                        if (next != combo) combo = next;
                        vals = ComboToValues(_regBase, combo);
                    }
                }
                ReaderSetCW(false);
                _log.Push("system", "-", "-", "功率扫描结束：共 " + _scanPoints.Count + " 点（RES 实测斜率 " +
                    (_resStepDbX10 / 10.0).ToString("+0.0;-0.0") + " dB/档）");
            }
            catch (Exception ex)
            {
                _log.Push("system", "-", "-", "功率扫描异常: " + ex.Message);
            }
            finally
            {
                try { ReaderSetCW(false); } catch { }
                lock (_lock) { _scanRunning = false; _progress["cwOn"] = false; }
                try { _scanCts?.Dispose(); } catch { }
                _scanCts = null;
            }
        }

        /* ---------------- 手动调试 ---------------- */
        public JObject GetRegisters()
        {
            uint s = _scdac, l = _lpf, r = _res, f = _fir;
            if (ReaderReal)
            {
                ReaderRegRead(0x00, 0x0C44, out s);
                ReaderRegRead(0x00, 0x0C45, out l);
                ReaderRegRead(0x00, 0x0C46, out r);
                ReaderRegRead(0x00, 0x0D44, out f);
                lock (_lock) { _scdac = s; _lpf = l; _res = r; _fir = f; _lastWritten = null; }
            }
            return new JObject { ["scdac"] = s, ["lpf"] = l, ["res"] = r, ["fir"] = f };
        }

        /// <summary>恢复寄存器「非控制位」（含功率使能位）：读当前 4 寄存器 → 非控制位取 ini 配置的安全基底、
        /// 控制位保留当前值 → 按标准写序写回。用于修复被整值覆盖清零导致 PA 无输出的寄存器（无需断电）。</summary>
        public JObject RestoreRegisterBase()
        {
            try
            {
                var cfg = Config;
                long r44 = (long)cfg["restore"]["c44"], r45 = (long)cfg["restore"]["c45"];
                long r46 = (long)cfg["restore"]["c46"], rD44 = (long)cfg["restore"]["d44"];
                var cur = ReadRegBase();
                uint n44 = MergeNonCtrlFrom(cur.b44, (uint)r44, 9, 8);
                uint n45 = MergeNonCtrlFrom(cur.b45, (uint)r45, 5, 4);
                uint n46 = MergeNonCtrlFrom(cur.b46, (uint)r46, 7, 4);
                uint nD44 = MergeNonCtrlFrom(cur.bD44, (uint)rD44, 6, 0);
                _log.Push("reader", "-", "-", "恢复寄存器基底：读回 0x0C44=0x" + cur.b44.ToString("X8") + " 0x0C45=0x" + cur.b45.ToString("X8") +
                    " 0x0C46=0x" + cur.b46.ToString("X8") + " 0x0D44=0x" + cur.bD44.ToString("X8") +
                    " → 还原非控制位后 0x0C44=0x" + n44.ToString("X8") + " 0x0C45=0x" + n45.ToString("X8") +
                    " 0x0C46=0x" + n46.ToString("X8") + " 0x0D44=0x" + nD44.ToString("X8"));
                bool ok = WritePowerRegs(n44, n45, n46, nD44);
                lock (_lock) { _scdac = n44; _lpf = n45; _res = n46; _fir = nD44; }
                _regBase = (n44, n45, n46, nD44);
                _lastWritten = (n44, n45, n46, nD44);   // 刚整组写入
                var after = GetRegisters();
                return new JObject
                {
                    ["ok"] = ok,
                    ["before"] = new JObject { ["scdac"] = cur.b44, ["lpf"] = cur.b45, ["res"] = cur.b46, ["fir"] = cur.bD44 },
                    ["after"] = after,
                    ["desc"] = "非控制位已还原为 ini 安全基底（控制位保持当前档位）"
                };
            }
            catch (Exception ex)
            {
                _log.Push("reader", "-", "-", "恢复寄存器基底失败: " + ex.Message);
                return new JObject { ["ok"] = false, ["error"] = ex.Message };
            }
        }

        /// <summary>非控制位取 restore 的值、控制位 bit[hi:lo] 保留当前值</summary>
        private static uint MergeNonCtrlFrom(uint cur, uint restore, int hi, int lo)
        {
            uint mask = (uint)(((1 << (hi - lo + 1)) - 1) << lo);
            return (restore & ~mask) | (cur & mask);
        }

        public JObject WriteRegisters(uint s, uint l, uint r, uint f)
        {
            lock (_lock) { _scdac = s; _lpf = l; _res = r; _fir = f; }
            WritePowerRegs(s, l, r, f);
            return GetRegisters();
        }

        /// <summary>手动调试锁频：锁定读写器频率并同步功率计测量频率（存为标定值时记录该频率作锚点用）</summary>
        public JObject LockFreqManual(double freqMhz)
        {
            if (freqMhz <= 0) return new JObject { ["ok"] = false, ["detail"] = "频率无效: " + freqMhz + " MHz" };
            int khz = (int)Math.Round(freqMhz * 1000);
            if (!ReaderLockFreq(khz)) return new JObject { ["ok"] = false, ["detail"] = "锁频失败（" + khz + " kHz）" };
            lock (_lock) { _lastFreqKhz = khz; _lastSetFreqKhz = 0; }
            try { _meter.SetFrequency(khz * 1000.0); _lastSetFreqKhz = khz; }
            catch (Exception ex) { _log.Push("meter", "-", "-", "功率计切频失败: " + ex.Message); }
            return new JObject { ["ok"] = true, ["freqKhz"] = khz };
        }

        public double MeasureOnce()
        {
            // 功率计未启用（ini [Meter] Enable=false）：屏蔽取功率功能，但读写器操作（锁频/写寄存器/开场/关场）不受影响
            if (!MeterEnabled)
                throw new InstrumentException("功率计未启用（配置 [Meter] Enable=false），如需测量请在配置中启用功率计");
            try
            {
                // 频率仅在校准锁频后设置一次（同频不重复切频，避免真实设备命令阻塞拖慢测量）
                if (_lastFreqKhz > 0 && _lastSetFreqKhz != _lastFreqKhz)
                {
                    try { _meter.SetFrequency(_lastFreqKhz * 1000.0); _lastSetFreqKhz = _lastFreqKhz; }
                    catch { } // 频率设置失败不中断测量
                }
                double raw = _meter.Measure();
                // 模拟功率计的读数即实际输出（不模拟衰减器），线损补偿仅对真实功率计生效
                double ll = _meter is InstrumentSimulator ? 0 : (double)Config["meter"]["lineLoss"];
                return Math.Round((raw + ll) * 100) / 100;
            }
            catch (InstrumentException) { throw; }
            catch (Exception ex)
            {
                _log.Push("meter", "-", "-", "测量异常: " + ex.Message);
                throw new InstrumentException("功率计测量失败: " + ex.Message);
            }
        }

        /* ---------------- 功率遍历 internal 封装（SweepService 复用校准时序，保证寄存器写入方式一致） ---------------- */

        /// <summary>校准/扫描/单步任务运行中（功率遍历启动前互斥检查）</summary>
        internal bool SweepBusyByOther => _calibRunning || _scanRunning || _stepActive || _calibTestRunning;

        /// <summary>遍历开场准备：锁频 → 刷新锁频状态 → 回读寄存器基底（锁频可能复位寄存器，必须先锁频再回读）→ 功率计切频</summary>
        internal bool SweepPrepareFreq(int freqKhz, double freqMhz)
        {
            if (!ReaderLockFreq(freqKhz)) return false;
            lock (_lock) { _lastFreqKhz = freqKhz; _lastSetFreqKhz = 0; }
            ReadRegBase();
            try { _meter.SetFrequency(freqMhz * 1000000.0); _lastSetFreqKhz = freqKhz; }
            catch (Exception ex) { _log.Push("meter", "-", "-", "功率计切频失败: " + ex.Message); }
            return true;
        }

        /// <summary>遍历写组合：以回读基底 SetBits 只改控制位（SCDAC bit[9:8]/LPF bit[5:4]/RES bit[7:4]/FIR bit[6:0]），
        /// 其余 bit 原样保留；按标准写序 0x0C46→0x0C45→0x0C44→0x0D44 落盘（与校准完全一致）</summary>
        internal bool SweepWriteCombo((int s, int l, int r, int f) combo)
        {
            var vals = ComboToValues(_regBase, combo);
            lock (_lock) { _scdac = vals.s; _lpf = vals.l; _res = vals.r; _fir = vals.f; }
            SyncSimMeter((uint)combo.s, (uint)combo.l, (uint)combo.r, (uint)combo.f);
            return WritePowerRegs(vals.s, vals.l, vals.r, vals.f);
        }

        /// <summary>遍历开场/关场（与校准同协议帧），同步 cwOn 状态到进度</summary>
        internal bool SweepSetCW(bool on)
        {
            bool ok = ReaderSetCW(on);
            lock (_lock) { _progress["cwOn"] = ok && on; }
            return ok;
        }

        /// <summary>遍历测量：走 MeasureOnce（含线损补偿与频率跟随）</summary>
        internal double SweepMeasure() => MeasureOnce();

        /* ================================================================
           表驱动功率校准核心（规格 v1.0）：
           T0 查表选档(零测量) → T1 实测验证 → T2 表局部斜率夹逼插值 FIR 精调
           → T3 两级回退（实测 FIR 窗口扫描 → 两阶段算法）。
           每频点先做 2 点表锚定 Δ(P)=a+b·P，吸收批次/频点/温度的系统性偏移。
           所有测量走统一时序：写寄存器(46→45→44→D44,关场状态)→开场→等待→测量→关场→分段冷却。
           ================================================================ */

        /// <summary>参考表提供者（MainForm 注入：() => _sweep.CurrentTable，表重载后实例刷新）</summary>
        private Func<SweepTable> _tableProvider;
        internal void AttachSweepTable(Func<SweepTable> provider) => _tableProvider = provider;

        // 锚定状态（每频点更新）
        private double _anchorA = 0, _anchorB = 0;      // Δ(P) = a + b·P（dB）
        private double _anchoredFreq = -1;              // 已锚定频率（MHz；同频不重复锚定）
        private double _rtCompAccum = 0;                // 实时补偿累计量（dB，相对锚定值 a；每频点锚定时清零）

        /* ---------------- 表补偿实时修正 ----------------
           校准中每次实测「表来源组合」后，与锚定修正后的表预测求残差（实测 − 预测），
           按平滑系数并入锚定偏移 a（斜率 b 保持锚定值，单点残差不改形状）——
           吸收校准过程中的温度/链路慢漂移，使下一个功率点的查表选档
           （SelectAperture 以 pred = P + (a + b·P) 修正）一步贴近目标，减少插值/换档轮次。
           安全阀：|残差| > 2 dB 视为饱和/毛刺不采纳；a 累计钳位 ±6 dB；
           锚定斜率 b 与残差更新互不干扰（更新只动 a）。 */
        private const double RtCompAlpha = 0.5;         // EMA 平滑系数（0.5：抗单次测量噪声）
        private const double RtCompMaxResidualDb = 2.0; // 残差门限（dB）：超值不采纳
        private const double RtCompClampDb = 6.0;       // 锚定偏移 a 总量钳位（dB）

        private void UpdateTableCompensation(double freqMhz, (int s, int l, int r, int f) combo, double measured, bool singleStep, bool enable)
        {
            try
            {
                if (!enable) return;                                        // ini [Calibration] RtCompEnable=0 关闭
                if (Math.Abs(freqMhz - _anchoredFreq) > 0.001) return;   // 本频点未锚定（无锚定参数，无残差基准）
                var table = _tableProvider?.Invoke();
                if (table == null || table.Count == 0) return;
                double? pRaw = table.ComboPower(freqMhz, combo.s, combo.l, combo.r, combo.f);
                if (pRaw == null) return;                                // 组合不在表内（插值码无邻近表行）
                double pPred = pRaw.Value + (_anchorA + _anchorB * pRaw.Value);
                double residual = measured - pPred;
                if (Math.Abs(residual) > RtCompMaxResidualDb) return;    // 异常残差不采纳
                double pre = _anchorA;
                _anchorA = Math.Max(-RtCompClampDb, Math.Min(RtCompClampDb, _anchorA + residual * RtCompAlpha));
                double da = _anchorA - pre;                              // 钳位后实际生效量（累计/日志按此计）
                _rtCompAccum += da;
                // 可观测性：显著修正（≥0.1dB）记入步骤日志；tableInfo 始终带实时补偿量
                if (Math.Abs(da) >= 0.1)
                {
                    string msg = "表补偿实时修正：实测 " + measured.ToString("F2") + " vs 表预测 " + pPred.ToString("F2") +
                        " dB（残差 " + (residual >= 0 ? "+" : "") + residual.ToString("F2") + "）→ 锚定偏移 a " +
                        (da >= 0 ? "+" : "") + da.ToString("F2") + "（累计实时补偿 " + (_rtCompAccum >= 0 ? "+" : "") +
                        _rtCompAccum.ToString("F2") + " dB），下一功率点查表按新偏移选档";
                    if (singleStep) StepAddLog(msg, "run"); else AddStep(msg, "run");
                }
                if (_tableInfo != null)
                {
                    _tableInfo["rtComp"] = Math.Round(_rtCompAccum, 2);
                    lock (_lock) { _progress["tableInfo"] = (JObject)_tableInfo.DeepClone(); }
                }
            }
            catch { }
        }
        private (int s, int l, int r, int f)? _anchorLowCombo, _anchorHighCombo;  // 锚定组合（T1 选中时免重测）
        private JObject _tableInfo = new JObject();     // 进度/界面显示的表状态

        /// <summary>表驱动算法参数（ini [Calibration]，每次校准开始读取）</summary>
        private struct AlgoParams
        {
            public int FirCenter;       // 搜索中心码（默认 0x44）
            public int FirRadius;       // 孔径半径 K（默认 16）
            public int FineRounds;      // 插值精调最大轮数（默认 3）
            public bool AnchorEnable;   // 每频点 2 点表锚定
            public double ShapeWarnDb;  // 锚定形状告警阈值
            public double HighPwrDbm;   // 大功率冷却阈值（0=不区分）
            public double HighPwrFactor;// 大功率冷却倍率
            public int GearTries;       // FIR 用尽后允许再换几个模拟档继续搜索（ini GearTries，默认 4）
            public bool RtCompEnable;   // 表补偿实时修正（实测残差实时并入锚定偏移，加速下一点查表逼近）
            public int FirLo => Math.Max(0, Math.Min(0x7F, FirCenter - FirRadius));
            public int FirHi => Math.Max(0, Math.Min(0x7F, FirCenter + FirRadius));
        }

        private static AlgoParams ReadAlgoParams(JObject cfg)
        {
            var ap = new AlgoParams { FirCenter = 0x44, FirRadius = 16, FineRounds = 3, GearTries = 4, AnchorEnable = true, ShapeWarnDb = 0.5, HighPwrDbm = 30, HighPwrFactor = 2, RtCompEnable = true };
            try
            {
                if (cfg["firCenter"] != null) ap.FirCenter = Math.Max(0, Math.Min(0x7F, (int)cfg["firCenter"]));
                if (cfg["firRadius"] != null) ap.FirRadius = Math.Max(1, Math.Min(0x7F, (int)cfg["firRadius"]));
                if (cfg["firFineRounds"] != null) ap.FineRounds = Math.Max(1, (int)cfg["firFineRounds"]);
                if (cfg["gearTries"] != null) ap.GearTries = Math.Max(0, (int)cfg["gearTries"]);
                if (cfg["anchorEnable"] != null) ap.AnchorEnable = (bool)cfg["anchorEnable"];
                if (cfg["anchorShapeWarnDb"] != null) ap.ShapeWarnDb = (double)cfg["anchorShapeWarnDb"];
                if (cfg["highPwrDbm"] != null) ap.HighPwrDbm = (double)cfg["highPwrDbm"];
                if (cfg["highPwrFactor"] != null) ap.HighPwrFactor = Math.Max(1, (double)cfg["highPwrFactor"]);
                if (cfg["rtCompEnable"] != null) ap.RtCompEnable = (bool)cfg["rtCompEnable"];
            }
            catch { }
            return ap;
        }

        /// <summary>分段冷却时间：实测 ≥ HighPwrDbm（>0 时）→ CoolDownMs × HighPwrFactor，否则 CoolDownMs</summary>
        private static int CoolDownFor(double measuredP, JObject cfg, in AlgoParams ap)
        {
            int cool = Math.Max(0, (int)cfg["coolDownMs"]);
            if (ap.HighPwrDbm > 0 && measuredP >= ap.HighPwrDbm)
                return (int)Math.Round(cool * ap.HighPwrFactor);
            return cool;
        }

        /// <summary>本频点内某组合的既有实测值（含锚点），有则免重测（缓存复用）</summary>
        private double? CachedMeasure(double freq, (int s, int l, int r, int f) combo)
        {
            lock (_lock)
            {
                foreach (var m in _measCache)
                    if (Math.Abs(m.freq - freq) < 0.001 && m.combo == combo) return m.measured;
                return null;
            }
        }

        /// <summary>统一测量循环（自动校准用，可取消）：写寄存器(关场态)→开场→等待→测量→关场→分段冷却。
        /// 返回实测功率（模拟器同步模型期望值；真实功率计失败回退模型值——与旧校准口径一致）。</summary>
        private async Task<double> MeasureCycleAsync((int s, int l, int r, int f) combo, JObject cfg, AlgoParams ap,
            CancellationToken ct, double targetForSim, int iter)
        {
            var vals = ComboToValues(_regBase, combo);
            lock (_lock) { _scdac = vals.s; _lpf = vals.l; _res = vals.r; _fir = vals.f; }
            SyncSimMeter((uint)combo.s, (uint)combo.l, (uint)combo.r, (uint)combo.f);
            if (!WritePowerRegsDelta(vals.s, vals.l, vals.r, vals.f))
                throw new InstrumentException("寄存器写入失败（SCDAC=" + combo.s + " LPF=" + combo.l + " RES=" + combo.r + " FIR=0x" + combo.f.ToString("X2") + "）");
            if (!ReaderSetCW(true))
                throw new InstrumentException("开场失败");
            lock (_lock) { _progress["cwOn"] = true; }
            await Task.Delay(Math.Max(0, (int)cfg["cwSettleMs"]), ct).ContinueWith(t => { });
            double m = MeasureForCalib(targetForSim, combo, iter);
            lock (_lock) { _progress["measured"] = Math.Round(m * 100) / 100; }   // 界面实时读数/曲线数据源
            LogMeterMeasure(m);
            ReaderSetCW(false);
            lock (_lock) { _progress["cwOn"] = false; }
            int cool = CoolDownFor(m, cfg, ap);
            if (cool > 0) await Task.Delay(cool, ct).ContinueWith(t => { });
            return m;
        }

        /// <summary>统一测量循环（单步校准用，同步 Thread.Sleep 版，时序与异步版完全一致）</summary>
        private double MeasureCycleSync((int s, int l, int r, int f) combo, JObject cfg, in AlgoParams ap, double targetForSim)
        {
            var vals = ComboToValues(_regBase, combo);
            lock (_lock) { _scdac = vals.s; _lpf = vals.l; _res = vals.r; _fir = vals.f; }
            SyncSimMeter((uint)combo.s, (uint)combo.l, (uint)combo.r, (uint)combo.f);
            if (!WritePowerRegsDelta(vals.s, vals.l, vals.r, vals.f))
                throw new InstrumentException("寄存器写入失败");
            if (!ReaderSetCW(true))
                throw new InstrumentException("开场失败");
            _progress["cwOn"] = true;
            int settle = Math.Max(0, (int)cfg["cwSettleMs"]);
            if (settle > 0) System.Threading.Thread.Sleep(settle);
            double m = MeasureForCalib(targetForSim, combo, 0);
            _progress["measured"] = Math.Round(m * 100) / 100;
            LogMeterMeasure(m);
            ReaderSetCW(false);
            _progress["cwOn"] = false;
            int cool = CoolDownFor(m, cfg, ap);
            if (cool > 0) System.Threading.Thread.Sleep(cool);
            return m;
        }

        /// <summary>每频点 2 点表锚定：取表中(孔径内)原始功率最接近 PwrMin/PwrMax 的行各实测一次，
        /// 拟合 Δ(P)=a+b·P 吸收批次/频点/温度的系统性偏移；|Δhigh−Δlow| 超阈值记形状告警。
        /// 锚点实测同时写入 _measCache（后续功率点选中同组合时免重测）。返回是否成功。</summary>
        private async Task<bool> AnchorTableAsync(JObject cfg, double freqMhz, AlgoParams ap, CancellationToken ct)
        {
            var table = _tableProvider?.Invoke();
            if (table == null || table.Count == 0)
            {
                _anchorA = 0; _anchorB = 0; _rtCompAccum = 0;
                _tableInfo = new JObject { ["note"] = "无参考表（全程实测搜索/逐点递进）", ["points"] = 0 };
                AddStep("无功率遍历参考表：选档退化为继承递进 + 实测搜索（建议先遍历或在 ini [Sweep] DataPath 指定表）", "err");
                return false;
            }
            double pwrMin = (double)cfg["pwrMin"], pwrMax = (double)cfg["pwrMax"];
            var lowRow = table.NearestApertureRaw(freqMhz, pwrMin, ap.FirCenter, ap.FirRadius);
            var highRow = table.NearestApertureRaw(freqMhz, pwrMax, ap.FirCenter, ap.FirRadius);
            if (lowRow == null || highRow == null)
            {
                _anchorA = 0; _anchorB = 0; _rtCompAccum = 0;
                _tableInfo = new JObject { ["note"] = "表内孔径范围无数据行", ["points"] = table.Count };
                AddStep("参考表孔径（FIR 0x" + ap.FirLo.ToString("X2") + "~0x" + ap.FirHi.ToString("X2") + "）内无数据，选档退化为继承递进", "err");
                return false;
            }
            var lc = (lowRow.Value.S, lowRow.Value.L, lowRow.Value.R, lowRow.Value.F);
            var hc = (highRow.Value.S, highRow.Value.L, highRow.Value.R, highRow.Value.F);
            _anchorLowCombo = lc; _anchorHighCombo = hc;
            // 锚点测量（已在缓存中则复用）
            double mLow = await MeasureCycleAsync(lc, cfg, ap, ct, lowRow.Value.Power, 0);
            RecordMeas(freqMhz, mLow, lc);
            double mHigh = hc == lc ? mLow : await MeasureCycleAsync(hc, cfg, ap, ct, highRow.Value.Power, 0);
            RecordMeas(freqMhz, mHigh, hc);
            double dLow = mLow - lowRow.Value.Power, dHigh = mHigh - highRow.Value.Power;
            double pLo = lowRow.Value.Power, pHi = highRow.Value.Power;
            double a, b;
            if (Math.Abs(pHi - pLo) > 0.5) { b = (dHigh - dLow) / (pHi - pLo); a = dLow - b * pLo; }
            else { b = 0; a = (dLow + dHigh) / 2; }
            _anchorA = a; _anchorB = b; _rtCompAccum = 0;   // 锚定重拟 → 实时补偿累计清零
            _anchoredFreq = freqMhz;
            bool shapeWarn = Math.Abs(dHigh - dLow) > ap.ShapeWarnDb;
            _tableInfo = new JObject
            {
                ["file"] = Path.GetFileName(table.SourcePath),
                ["path"] = table.SourcePath,
                ["points"] = table.Count,
                ["fileTime"] = table.FileTime.ToString("yyyy-MM-dd HH:mm"),
                ["freqMatch"] = table.HasFreq(freqMhz),
                ["dLow"] = Math.Round(dLow, 2), ["dHigh"] = Math.Round(dHigh, 2),
                ["anchored"] = true, ["shapeWarn"] = shapeWarn
            };
            lock (_lock) { _progress["tableInfo"] = (JObject)_tableInfo.DeepClone(); }
            AddStep("表锚定[" + freqMhz.ToString("0.###", CultureInfo.InvariantCulture) + "MHz]：低点Δ" +
                (dLow >= 0 ? "+" : "") + dLow.ToString("F2") + " 高点Δ" + (dHigh >= 0 ? "+" : "") + dHigh.ToString("F2") +
                " dB（表 " + table.Count + " 点，" + Path.GetFileName(table.SourcePath) + "）", "done");
            if (!table.HasFreq(freqMhz))
                AddStep("参考表非本频点数据（按全表 + 锚定偏移修正使用）", "err");
            if (shapeWarn)
                AddStep("锚定形状告警：|Δ高−Δ低|=" + Math.Abs(dHigh - dLow).ToString("F2") + " dB 超过 " + ap.ShapeWarnDb.ToString("0.#") +
                    "，表与本板功率响应形状偏差较大（本频点可能较多走实测回退）", "err");
            return true;
        }

        /// <summary>每频点 2 点表锚定（单步模式同步版，逻辑与 AnchorTableAsync 一致；日志记入单步步骤列表）</summary>
        private void AnchorTableSync(JObject cfg, double freqMhz, in AlgoParams ap)
        {
            var table = _tableProvider?.Invoke();
            if (table == null || table.Count == 0)
            {
                _anchorA = 0; _anchorB = 0; _rtCompAccum = 0;
                StepAddLog("无功率遍历参考表：选档退化为继承递进（建议先遍历或指定 ini [Sweep] DataPath）", "err");
                return;
            }
            double pwrMin = (double)cfg["pwrMin"], pwrMax = (double)cfg["pwrMax"];
            var lowRow = table.NearestApertureRaw(freqMhz, pwrMin, ap.FirCenter, ap.FirRadius);
            var highRow = table.NearestApertureRaw(freqMhz, pwrMax, ap.FirCenter, ap.FirRadius);
            if (lowRow == null || highRow == null)
            {
                _anchorA = 0; _anchorB = 0; _rtCompAccum = 0;
                StepAddLog("参考表孔径内无数据行，选档退化为继承递进", "err");
                return;
            }
            var lc = (lowRow.Value.S, lowRow.Value.L, lowRow.Value.R, lowRow.Value.F);
            var hc = (highRow.Value.S, highRow.Value.L, highRow.Value.R, highRow.Value.F);
            _anchorLowCombo = lc; _anchorHighCombo = hc;
            double mLow = MeasureCycleSync(lc, cfg, ap, lowRow.Value.Power);
            RecordMeas(freqMhz, mLow, lc);
            double mHigh = hc == lc ? mLow : MeasureCycleSync(hc, cfg, ap, highRow.Value.Power);
            RecordMeas(freqMhz, mHigh, hc);
            double dLow = mLow - lowRow.Value.Power, dHigh = mHigh - highRow.Value.Power;
            double pLo = lowRow.Value.Power, pHi = highRow.Value.Power;
            double a, b;
            if (Math.Abs(pHi - pLo) > 0.5) { b = (dHigh - dLow) / (pHi - pLo); a = dLow - b * pLo; }
            else { b = 0; a = (dLow + dHigh) / 2; }
            _anchorA = a; _anchorB = b; _rtCompAccum = 0;   // 锚定重拟 → 实时补偿累计清零
            _anchoredFreq = freqMhz;
            bool shapeWarn = Math.Abs(dHigh - dLow) > ap.ShapeWarnDb;
            _tableInfo = new JObject
            {
                ["file"] = Path.GetFileName(table.SourcePath), ["path"] = table.SourcePath,
                ["points"] = table.Count, ["fileTime"] = table.FileTime.ToString("yyyy-MM-dd HH:mm"),
                ["freqMatch"] = table.HasFreq(freqMhz),
                ["dLow"] = Math.Round(dLow, 2), ["dHigh"] = Math.Round(dHigh, 2),
                ["anchored"] = true, ["shapeWarn"] = shapeWarn
            };
            lock (_lock) { _progress["tableInfo"] = (JObject)_tableInfo.DeepClone(); }
            StepAddLog("表锚定：低点Δ" + (dLow >= 0 ? "+" : "") + dLow.ToString("F2") + " 高点Δ" + (dHigh >= 0 ? "+" : "") + dHigh.ToString("F2") +
                " dB（表 " + table.Count + " 点）", "done");
            if (!table.HasFreq(freqMhz))
                StepAddLog("参考表非本频点数据（按全表 + 锚定偏移修正使用）", "err");
            if (shapeWarn)
                StepAddLog("锚定形状告警：|Δ高−Δ低|=" + Math.Abs(dHigh - dLow).ToString("F2") + " dB 超阈值，本频点可能较多走实测回退", "err");
        }

        /// <summary>单点求解结果</summary>
        private struct PointResult
        {
            public (int s, int l, int r, int f) combo;
            public (uint s, uint l, uint r, uint f) vals;
            public double measured;
            public bool ok;
            public string source;       // table / cache / interp / windowscan / legacy
            public int iterations;      // 测量次数
        }

        /// <summary>表驱动单功率点状态机（T0~T3，规格 §2/§3）</summary>
        private async Task<PointResult> SolvePointTableAsync(JObject cfg, (double freq, double target) pt,
            AlgoParams ap, CancellationToken ct, double errMin, double errMax)
        {
            var table = _tableProvider?.Invoke();
            var res = new PointResult { source = "inherit", iterations = 0 };
            var bestCombo = (s: 3, l: 3, r: 0, f: 0x44); double bestMeasured = 0, bestDist = double.MaxValue;

            (int s, int l, int r, int f) combo;
            // T0 选档（三方候选取最优，目标：最少测量次数）
            //   ①本轮缓存"带内命中" → 免测即达标（最快）
            //   ②跨模块种子（上一块板该目标的达标组合，实测确认 1 次）
            //   ③查表孔径选档（同一块板遍历表预测，锚定修正后）
            //     ②③按"预测功率距目标更近者"取胜，再退 ④缓存次优 ⑤继承上一点
            var cached = NearestCachedCombo(pt.freq, pt.target, errMin, errMax, out double cachedM);
            bool cachedInBand = cached.HasValue && DistToBand(cachedM - pt.target, errMin, errMax) <= 1e-6;
            SweepTable.Row? sel = null; double pred = 0;
            if (!cachedInBand && table != null && table.Count > 0)
                sel = table.SelectAperture(pt.freq, pt.target, _anchorA, _anchorB, ap.FirCenter, ap.FirRadius, errMin, errMax, out pred);
            CalibSeedTable.Row? seed = null;
            if (!cachedInBand && _seedTable != null) seed = _seedTable.Get(pt.freq, pt.target);

            if (cachedInBand)
            {
                combo = cached.Value;
                res.source = "cache";
                AddStep("选档：本轮缓存带内命中（该组合曾实测 " + cachedM.ToString("F2") + " dBm）SCDAC=" + combo.s + " LPF=" + combo.l +
                    " RES=" + combo.r + " FIR=0x" + combo.f.ToString("X2"), "run");
            }
            else
            {
                double seedDist = seed.HasValue ? Math.Abs(seed.Value.Power - pt.target) : double.MaxValue;
                double tblDist = sel.HasValue ? Math.Abs(pred - pt.target) : double.MaxValue;
                bool useSeed = seed.HasValue && (seedDist <= tblDist);
                if (useSeed)
                {
                    var sd = seed.Value;
                    combo = (sd.S, sd.L, sd.R, sd.F);
                    res.source = "seed";
                    AddStep("选档：跨模块种子起测 SCDAC=" + sd.S + " LPF=" + sd.L + " RES=" + sd.R + "h FIR=0x" + sd.F.ToString("X2") +
                        "（上一块板该目标实测 " + sd.Power.ToString("F2") + " dBm）", "run");
                }
                else if (sel.HasValue)
                {
                    var r0 = sel.Value;
                    combo = (r0.S, r0.L, r0.R, r0.F);
                    res.source = "table";
                    AddStep("选档：查表 SCDAC=" + combo.s + " LPF=" + combo.l + " RES=" + combo.r + " FIR=0x" + combo.f.ToString("X2") +
                        "（表预测 " + pred.ToString("F2") + " dBm，锚定修正后）", "run");
                }
                else if (cached.HasValue)
                {
                    combo = cached.Value;
                    res.source = "cache";
                    AddStep("选档：无种子且表无候选，取本轮缓存最近组合（曾实测 " + cachedM.ToString("F2") + " dBm）", "err");
                }
                else
                {
                    combo = _lastCalibCombo;
                    res.source = "inherit";
                    AddStep(table == null || table.Count == 0 ? "选档：无种子/无表，继承上一点组合" : "选档：表孔径内无候选，继承上一点组合", "err");
                }
            }

            // 逐轮逼近（T1 验证 → T2 插值）窗口内 FIR 精调；FIR 覆盖不了残差时换模拟档继续搜索
            double lastMeasured = 0;                     // 回退接线用：最近一次实测
            var triedGears = new HashSet<(int s, int l, int r)> { (combo.s, combo.l, combo.r) };
            int gearTry = 0;
            while (true)   // 模拟档循环
            {
            int round = 0;
            (int f, double m)? lastSame = null;    // 同组最近一次 (码, 实测)，用于实测斜率滚动更新
            bool gearExhausted = false;
            while (true)
            {
                ct.ThrowIfCancellationRequested();
                _pauseGate.Wait(ct);
                double measured;
                // 锚定组合免重测（其锚点实测已在缓存）；其余命中缓存亦复用（同频同组合）
                var cm = CachedMeasure(pt.freq, combo);
                bool anchorCombo = combo == _anchorLowCombo || combo == _anchorHighCombo;   // 锚定组合免重测（规格 §6.1）
                if (cm.HasValue && (round > 0 || res.source == "cache" || anchorCombo))
                {
                    measured = cm.Value;
                    AddStep("复用本频点既有实测 " + measured.ToString("F2") + " dBm（SCDAC=" + combo.s + "…FIR=0x" + combo.f.ToString("X2") + "）", "run");
                }
                else
                {
                    measured = await MeasureCycleAsync(combo, cfg, ap, ct, pt.target, round);
                    RecordMeas(pt.freq, measured, combo);
                    res.iterations++;
                    // 表补偿实时修正：实测残差并入锚定偏移 → 本点后续换档/下一功率点查表按新偏移选档
                    UpdateTableCompensation(pt.freq, combo, measured, false, ap.RtCompEnable);
                }
                double err = measured - pt.target;
                lastMeasured = measured;
                bool ok = err >= errMin && err <= errMax;
                double dist = DistToBand(err, errMin, errMax);
                if (dist < bestDist) { bestDist = dist; bestCombo = combo; bestMeasured = measured; }
                AddStep("实测 " + measured.ToString("F2") + " dBm，误差 " + (err >= 0 ? "+" : "") + err.ToString("F2") + " dB" +
                    (ok ? " ✓ 达标" : ""), ok ? "done" : "");
                if (ok) { return Fini(combo, measured, true, res.source, res.iterations); }
                if (round >= ap.FineRounds + 1) { gearExhausted = true; break; }    // 插值轮数用尽 → 换模拟档

                // T2 插值：斜率优先用最近两次同组实测，其次表局部实测斜率，最后名义模型
                double need = pt.target - measured;
                double slope = double.NaN;
                if (lastSame.HasValue && Math.Abs(combo.f - lastSame.Value.f) > 0)
                    slope = (measured - lastSame.Value.m) / (combo.f - lastSame.Value.f);
                if (double.IsNaN(slope) && table != null)
                    slope = table.FirSlopeNear(pt.freq, combo.s, combo.l, combo.r, combo.f);
                if (double.IsNaN(slope) || Math.Abs(slope) < 0.005)
                {
                    AddStep(Math.Abs(slope) < 0.005 && !double.IsNaN(slope)
                        ? "FIR 斜率≈0（饱和平台）" : "无可用 FIR 斜率", "err");
                    gearExhausted = true; break;   // → 换模拟档（再不行才走实测回退）
                }
                int fNew = combo.f + (int)Math.Round(need / slope);
                int fClamped = Math.Max(ap.FirLo, Math.Min(ap.FirHi, fNew));
                if (fClamped != fNew)
                    AddStep("插值码 0x" + Math.Max(0, Math.Min(0x7F, fNew)).ToString("X2") + " 超出孔径，钳位到 0x" + fClamped.ToString("X2") +
                        "（若仍不够将转实测搜索）", "err");
                if (fClamped == combo.f)
                {
                    AddStep("FIR 插值被孔径钳回当前码（0x" + combo.f.ToString("X2") + "，残差 " + need.ToString("F2") + " dB 超出 FIR 可调范围）", "err");
                    gearExhausted = true; break;   // → 换模拟档继续搜索
                }
                lastSame = (combo.f, measured);
                combo = (combo.s, combo.l, combo.r, fClamped);
                if (res.source == "table" || res.source == "inherit") res.source = "interp";
                AddStep("FIR 插值 → 0x" + fClamped.ToString("X2") + "（需 " + (need >= 0 ? "+" : "") + need.ToString("F2") +
                    " dB，斜率 " + slope.ToString("F3") + " dB/码）", "run");
                round++;
            }

            // ── 模拟档换档：FIR 窗口覆盖不了残差 → 从表中另选“预测更接近目标”的模拟档继续搜索 ──
            if (!gearExhausted) break;
            if (gearTry >= ap.GearTries) { AddStep("已尝试 " + ap.GearTries + " 个模拟档仍无法入带 → 转实测回退", "err"); break; }
            SweepTable.Row? ng = null; double np = 0;
            if (table != null && table.Count > 0)
                ng = table.SelectAperture(pt.freq, pt.target, _anchorA, _anchorB, ap.FirCenter, ap.FirRadius, errMin, errMax, out np, triedGears);
            if (ng == null) { AddStep("表中无其它可用模拟档 → 转实测回退", "err"); break; }
            gearTry++;
            var g = ng.Value;
            triedGears.Add((g.S, g.L, g.R));
            combo = (g.S, g.L, g.R, g.F);
            res.source = "table";
            AddStep("换模拟档（第 " + gearTry + " 次）：SCDAC=" + g.S + " LPF=" + g.L + " RES=" + g.R + "h FIR=0x" + g.F.ToString("X2") +
                "（表预测 " + np.ToString("F2") + " dBm）→ 继续搜索", "run");
            continue;
            }   // 模拟档循环结束

            // T3 回退A：实测 FIR 窗口扫描（从中心向外粗步进定位夹逼，再插值验证）
            var scan = await WindowScanAsync(cfg, pt, ap, ct, errMin, errMax, combo);
            if (scan.ok) { scan.iterations += res.iterations; return scan; }
            var scanBest = scan.iterations > 0 ? scan.combo : combo;
            double scanBestM = scan.iterations > 0 ? scan.measured : lastMeasured;
            if (bestDist == double.MaxValue ||
                DistToBand(scanBestM - pt.target, errMin, errMax) < bestDist)
            { bestCombo = scanBest; bestMeasured = scanBestM; bestDist = DistToBand(scanBestM - pt.target, errMin, errMax); }

            // T3 回退B：两阶段算法（StepToward，旧路径最终兜底）
            var legacy = await LegacySolveAsync(cfg, pt, ap, ct, errMin, errMax, scanBest);
            if (legacy.ok) { legacy.iterations += res.iterations + scan.iterations; return legacy; }
            if (Math.Abs(legacy.measured) > 0.001 &&
                DistToBand(legacy.measured - pt.target, errMin, errMax) < DistToBand(bestMeasured - pt.target, errMin, errMax))
            { bestCombo = legacy.combo; bestMeasured = legacy.measured; }

            return Fini(bestCombo, bestMeasured, false, "legacy", res.iterations + scan.iterations + legacy.iterations);
        }

        private PointResult Fini((int s, int l, int r, int f) combo, double measured, bool ok, string source, int iterations)
        {
            return new PointResult { combo = combo, vals = ComboToValues(_regBase, combo), measured = measured, ok = ok, source = source, iterations = iterations };
        }

        /// <summary>回退A：实测 FIR 窗口扫描。中心码起步、粗步长 max(1,K/2) 对称外扩定位夹逼区间，
        /// 区间内插值 1 码验证；增码方向连续 2 次功率变化 &lt;0.05dB 判饱和停止。
        /// analog = T0/T2 已定格的模拟组合（换模拟档属回退B 职责）。</summary>
        private async Task<PointResult> WindowScanAsync(JObject cfg, (double freq, double target) pt, AlgoParams ap,
            CancellationToken ct, double errMin, double errMax, (int s, int l, int r, int f) analog)
        {
            int step = Math.Max(1, ap.FirRadius / 2);
            var codes = new List<int>();
            for (int k = 0; k <= ap.FirRadius; k += step)
            {
                int up = ap.FirCenter + k, dn = ap.FirCenter - k;
                if (k == 0) { codes.Add(ap.FirCenter); continue; }
                if (up <= ap.FirHi) codes.Add(up);
                if (dn >= ap.FirLo) codes.Add(dn);
            }
            var combo = analog;
            int n = 0;                                  // 本段测量次数
            var meas = new List<(int f, double p)>();
            double lastUpP = double.NaN, prevUpP = double.NaN;  // 饱和检测（增码方向）
            foreach (var f in codes)
            {
                ct.ThrowIfCancellationRequested();
                _pauseGate.Wait(ct);
                var c = (combo.s, combo.l, combo.r, f);
                var cm = CachedMeasure(pt.freq, c);
                double m;
                if (cm.HasValue) m = cm.Value;
                else
                {
                    m = await MeasureCycleAsync(c, cfg, ap, ct, pt.target, n);
                    RecordMeas(pt.freq, m, c);
                    n++;
                }
                meas.Add((f, m));
                if (!double.IsNaN(lastUpP)) { prevUpP = lastUpP; }
                lastUpP = m;
                // 夹逼即停（找到第一对包住目标的相邻码）
                var srt = meas.OrderBy(x => x.f).ToList();
                for (int i = 0; i + 1 < srt.Count; i++)
                {
                    double eLo = srt[i].p - pt.target, eHi = srt[i + 1].p - pt.target;
                    if (eLo <= 0 && eHi >= 0 && srt[i].p != srt[i + 1].p)
                    {
                        int fi = InterpFir(srt[i].f, srt[i].p, srt[i + 1].f, srt[i + 1].p, pt.target, ap);
                        if (fi == srt[i].f || fi == srt[i + 1].f)
                        {
                            var pick = Math.Abs(srt[i].p - pt.target) <= Math.Abs(srt[i + 1].p - pt.target) ? srt[i] : srt[i + 1];
                            return Fini((combo.s, combo.l, combo.r, pick.f), pick.p, InBand(pick.p - pt.target, errMin, errMax), "windowscan", n);
                        }
                        var c2 = (combo.s, combo.l, combo.r, fi);
                        double m2 = await MeasureCycleAsync(c2, cfg, ap, ct, pt.target, n);
                        RecordMeas(pt.freq, m2, c2);
                        n++;
                        return Fini(c2, m2, InBand(m2 - pt.target, errMin, errMax), "windowscan", n);
                    }
                }
                // 饱和：增码方向连续 2 次变化 < 0.05dB → 本组合到顶
                if (!double.IsNaN(prevUpP) && Math.Abs(m - lastUpP) < 0.05 && Math.Abs(lastUpP - prevUpP) < 0.05 && f > ap.FirCenter) break;
                if (n > ap.FineRounds + 6) break;   // 扫描预算上限
            }
            // 未夹住目标：取扫描中最接近者转回退B
            if (meas.Count > 0)
            {
                var best = meas.OrderBy(x => Math.Abs(x.p - pt.target)).First();
                return new PointResult { combo = (combo.s, combo.l, combo.r, best.f), measured = best.p, ok = false, source = "windowscan", iterations = n };
                // ok=false → 调用方转回退B（combo/iterations 已带回）
            }
            var empty = new PointResult { iterations = 0 };
            return empty;
        }

        private static bool InBand(double err, double errMin, double errMax) => err >= errMin && err <= errMax;

        private static int InterpFir(int f1, double p1, int f2, double p2, double target, in AlgoParams ap)
        {
            double f = f1 + (target - p1) / (p2 - p1) * (f2 - f1);
            int fi = (int)Math.Round(f);
            return Math.Max(ap.FirLo, Math.Min(ap.FirHi, fi));
        }

        /// <summary>回退B：两阶段算法（StepToward 旧路径），窗口/孔径用旧 FIR 窗口 _firMin~_firMax</summary>
        private async Task<PointResult> LegacySolveAsync(JObject cfg, (double freq, double target) pt, AlgoParams ap,
            CancellationToken ct, double errMin, double errMax, (int s, int l, int r, int f) startCombo)
        {
            int maxIter = (int)cfg["maxIterations"];
            var combo = startCombo;
            (int s, int l, int r, int f) prevCombo = combo; double prevMeasured = 0; bool hasPrev = false;
            AddStep("回退：两阶段逼近算法（StepToward）", "err");
            int n = 0;
            for (int iter = 0; iter < maxIter; iter++)
            {
                ct.ThrowIfCancellationRequested();
                _pauseGate.Wait(ct);
                var cm = CachedMeasure(pt.freq, combo);
                double measured;
                if (cm.HasValue && iter > 0) measured = cm.Value;
                else
                {
                    measured = await MeasureCycleAsync(combo, cfg, ap, ct, pt.target, iter);
                    RecordMeas(pt.freq, measured, combo);
                    n++;
                }
                if (hasPrev) UpdateResSlope(prevCombo, combo, prevMeasured, measured);
                prevCombo = combo; prevMeasured = measured; hasPrev = true;
                double err = measured - pt.target;
                if (InBand(err, errMin, errMax)) return Fini(combo, measured, true, "legacy", n);
                var next = StepToward(combo, (int)Math.Round((pt.target - measured) * 10), _resStepDbX10, _firMin, _firMax);
                if (next == combo)
                {
                    AddStep("两阶段算法无可调手段，取最接近组合", "err");
                    break;
                }
                combo = next;
            }
            return Fini(combo, prevMeasured, false, "legacy", n);
        }

        /// <summary>参考表与锚定状态（/api/table/info 与界面显示）</summary>
        public JObject TableAnchorInfo()
        {
            var t = _tableProvider?.Invoke();
            var ap = ReadAlgoParams(Config);
            var info = t == null || t.Count == 0
                ? new JObject { ["note"] = "无参考表", ["points"] = 0 }
                : (JObject)_tableInfo.DeepClone();
            if (t != null && t.Count > 0)
            {
                var st = t.ApertureStats(ap.FirCenter, ap.FirRadius);
                info["file"] = Path.GetFileName(t.SourcePath);
                info["path"] = t.SourcePath;
                info["points"] = t.Count;
                try { info["fileTime"] = t.FileTime.ToString("yyyy-MM-dd HH:mm"); } catch { }
                info["apertureRows"] = st.rows;
                info["apertureFir"] = "0x" + st.firMin.ToString("X2") + "~0x" + st.firMax.ToString("X2");
                info["anchoredFreq"] = _anchoredFreq > 0 ? _anchoredFreq : null;
            }
            return info;
        }

        public bool SetCW(bool on)
        {
            bool ok = ReaderSetCW(on);
            // 同步 CW 状态到 progress（手动调试的开场/关场也走这里，WriteRegisters 路由据此判断是否测量）
            lock (_lock) { _progress["cwOn"] = ok && on; }
            return ok;
        }

        /// <summary>
        /// 手动调试"一键存为标定值"：把用户当前设置的寄存器值（32bit 原始值）+ 当前锁频频率 + 当前实测功率
        /// 写入 ini 作为基准种子。校准启动时先写入该组寄存器实测锚点功率：
        /// 与种子功率偏差超过 ±SeedCheckTolDb 判定发射异常并终止；偏差在容差内则据此修正模型偏差后开始逐点校准。
        /// </summary>
        public JObject SaveAsSeed(double? measuredDbM)
        {
            uint s, l, r, f;
            lock (_lock) { s = _scdac; l = _lpf; r = _res; f = _fir; }
            int freqKhz = _lastFreqKhz; // 保存标定值时的锁频频率；0=未锁频（锚点回退用第一校准点频率）
            double pwr = measuredDbM ?? 0; // 种子参考功率；0=未测量（校准锚点跳过发射异常判断）
            try
            {
                // 种子必须保存完整 32bit 寄存器原始值（十六进制），含非控制位——写入时原样恢复用户标定时的全部位
                _settings.Set("Calibration", "SeedSCDAC", "0x" + s.ToString("X8"));
                _settings.Set("Calibration", "SeedLPF", "0x" + l.ToString("X8"));
                _settings.Set("Calibration", "SeedRES", "0x" + r.ToString("X8"));
                _settings.Set("Calibration", "SeedFIR", "0x" + f.ToString("X2"));
                _settings.Set("Calibration", "SeedFreqKHZ", Math.Max(0, freqKhz).ToString());
                _settings.Set("Calibration", "SeedPowerDbM", pwr.ToString("0.##", CultureInfo.InvariantCulture));
                _settings.Save();
                string desc = "标定值 " + s + "/" + l + "/" + r + "/0x" + f.ToString("X2") +
                    (freqKhz > 0 ? " @ " + freqKhz + " kHz" : "（未锁频，频率未保存）") +
                    (pwr > 0 ? "，参考功率 " + pwr.ToString("F2") + " dBm" : "（无参考功率）");
                _log.Push("system", "-", "-", "手动调试已存为标定值（" + desc + "）");
                return new JObject
                {
                    ["ok"] = true,
                    ["seed"] = new JObject
                    {
                        ["scdac"] = (long)s, ["lpf"] = (long)l, ["res"] = (long)r, ["fir"] = (long)f,
                        ["freqKhz"] = freqKhz, ["power"] = pwr
                    },
                    ["desc"] = desc
                };
            }
            catch (Exception ex)
            {
                _log.Push("system", "-", "-", "存为标定值失败: " + ex.Message);
                return new JObject { ["ok"] = false, ["error"] = ex.Message };
            }
        }

        /// <summary>手动调试历史：优先采用调用方传入的实测功率（界面刚显示的读数，避免二次测量）；未传则现场测一次</summary>
        public JObject RecordHistory(string op, double? measured = null)
        {
            var m = measured ?? MeasureOnce();
            var rec = new JObject
            {
                ["time"] = Now(),
                ["scdac"] = _scdac, ["lpf"] = _lpf, ["res"] = _res, ["fir"] = _fir,
                ["measured"] = m, ["err"] = null, ["op"] = op
            };
            lock (_lock) { _history.Insert(0, rec); while (_history.Count > 500) _history.RemoveAt(_history.Count - 1); }
            return rec;
        }
        public List<JObject> GetHistory() { lock (_lock) return _history.Take(200).ToList(); }
        public void ClearHistory() { lock (_lock) _history.Clear(); }

        /* ---------------- 报告 ---------------- */
        /// <summary>构建报告：校准验证（功率审查）正常跑完且有数据 → 报告主体为最终轮验证结果；
        /// 否则（未启用 / 未跑 / 被中止）→ 报告主体为校准结果。reportMode 供前端区分标题与导出名。</summary>
        public JObject BuildReport()
        {
            List<JObject> pts;
            lock (_lock) pts = _calibPoints.ToList();
            if (pts.Count == 0) return null;

            List<JObject> vp = new List<JObject>();
            List<JObject> vr = new List<JObject>();
            string cv = "";
            bool ctDone = false, ctAborted = false;
            lock (_lock)
            {
                vp = _calibTestPoints.ToList(); vr = _calibTestRounds.ToList();
                cv = _calibTestVerdict; ctDone = _calibTestDone; ctAborted = _calibTestAborted;
            }
            // 验证完整结束（未被中止）且最终轮有数据 → 报告 = 功率审查报告
            bool useTest = ctDone && !ctAborted && vr.Count > 0 && vp.Count > 0;
            var body = useTest ? vp : pts;

            // 误差统计仅取有读数的点（测量失败点 measured/err=null、pass=false，计入失败数但不参与均值）
            var errs = body.Where(p => p["err"] != null && p["err"].Type != JTokenType.Null).Select(p => (double)p["err"]).ToList();
            double avg = errs.Count > 0 ? errs.Average() : 0;
            double std = errs.Count > 0 ? Math.Sqrt(errs.Select(e => (e - avg) * (e - avg)).Average()) : 0;
            int pass = body.Count(p => (bool)p["pass"]);
            double maxAbs = errs.Count > 0 ? errs.Max(e => Math.Abs(e)) : 0;
            return new JObject
            {
                ["reportMode"] = useTest ? "calibtest" : "calibration",
                ["total"] = body.Count, ["pass"] = pass, ["fail"] = body.Count - pass,
                ["avg"] = Math.Round(avg * 100) / 100,
                ["max"] = Math.Round(maxAbs * 100) / 100,
                ["std"] = Math.Round(std * 100) / 100,
                ["verdict"] = useTest
                    ? (cv.Length > 0 ? cv : (pass == body.Count ? "PASS" : "FAIL"))
                    : (pass == body.Count ? "PASS" : "FAIL"),
                ["oemSaved"] = Config["oem"] == null || (bool)Config["oem"]["saveEnable"],
                ["points"] = new JArray(body),
                ["over"] = new JArray(body.Where(p => !(bool)p["pass"])),
                ["calibration"] = new JObject
                {
                    ["total"] = pts.Count,
                    ["pass"] = pts.Count(p => (bool)p["pass"]),
                    ["fail"] = pts.Count(p => !(bool)p["pass"]),
                    ["verdict"] = pts.All(p => (bool)p["pass"]) ? "PASS" : "FAIL",
                    ["points"] = new JArray(pts)
                },
                ["calibTest"] = new JObject
                {
                    ["enabled"] = vr.Count > 0,
                    ["aborted"] = ctAborted,
                    ["total"] = vp.Count,
                    ["pass"] = vp.Count(x => (bool)x["pass"]),
                    ["fail"] = vp.Count(x => !(bool)x["pass"]),
                    ["verdict"] = cv.Length > 0 ? cv : (vp.Count > 0 && vp.All(x => (bool)x["pass"]) ? "PASS" : (vp.Count > 0 ? "FAIL" : "--")),
                    ["rounds"] = new JArray(vr),
                    ["errMin"] = Config["calibTest"] == null ? -0.1 : (double)Config["calibTest"]["errMin"],
                    ["errMax"] = Config["calibTest"] == null ? 0.7 : (double)Config["calibTest"]["errMax"],
                    ["points"] = new JArray(vp)
                }
            };
        }

        /* ---------------- OEM ---------------- */
        public JObject GetOemData(JObject cfg)
        {
            var entries = new JArray();
            lock (_lock)
                for (int i = 0; i < 37; i++)
                {
                    var e = _oemStore[i];
                    entries.Add(new JObject { ["dbm"] = i, ["reg44"] = e["reg44"], ["reg45"] = e["reg45"], ["reg46"] = e["reg46"], ["fir"] = e["fir"] });
                }
            return new JObject
            {
                ["baseAddr"] = cfg["oem"]["baseAddr"], ["addrStep"] = cfg["oem"]["addrStep"],
                ["fields"] = cfg["oem"]["fields"], ["entries"] = entries
            };
        }
        public void WriteOemData(JArray entries)
        {
            var cfg = Config;
            lock (_lock)
                foreach (var en in entries)
                {
                    int dbm = (int)Math.Round((double)en["dbm"]);
                    if (dbm < 0 || dbm > 36) continue;
                    _oemStore[dbm] = new JObject
                    {
                        ["reg44"] = en["reg44"], ["reg45"] = en["reg45"], ["reg46"] = en["reg46"], ["fir"] = en["fir"]
                    };
                    int baseAddr = (int)((long)cfg["oem"]["baseAddr"]) + dbm * (int)cfg["oem"]["addrStep"];
                    ReaderOemWrite(baseAddr, (uint)(long)en["reg44"]);
                    ReaderOemWrite(baseAddr + 1, (uint)(long)en["fir"]);
                    ReaderOemWrite(baseAddr + 2, (uint)(long)en["reg46"]);
                    ReaderOemWrite(baseAddr + 3, (uint)(long)en["reg45"]);
                }
        }

        /* TX_FIR 增益（dB ×10）：bit6=1/2 … bit0=1/128，g=1+Σ(1/2^(6-b))
           保留：SyncSimMeter 依赖它计算模型输出；标准点标定模块已移除（改为手动调试"一键存为标定值"） */
        private static int FirGainX10(uint fir)
        {
            double g = 1.0;
            for (int b = 6; b >= 0; b--)
                if (((fir >> b) & 1) == 1) g += 1.0 / Math.Pow(2, 6 - b);
            return (int)Math.Round(10 * 10 * Math.Log10(g));
        }

        public void Dispose()
        {
            // 取消全部后台流程的取消源（校准 _cts / 手动验证 _calibTestCts / 扫描 _scanCts），
            // 并放开暂停门控：若有任务阻塞在 Wait 上，先 Set 再 Dispose 才能让其收到取消而不是 ObjectDisposedException
            try { _cts?.Cancel(); } catch { }
            try { _calibTestCts?.Cancel(); } catch { }
            try { _scanCts?.Cancel(); } catch { }
            try { _pauseGate.Set(); } catch { }
            _pauseGate.Dispose();
        }
    }
}
