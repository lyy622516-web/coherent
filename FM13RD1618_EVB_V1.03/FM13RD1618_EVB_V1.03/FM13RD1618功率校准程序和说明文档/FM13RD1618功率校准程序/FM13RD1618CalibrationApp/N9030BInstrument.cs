using Agilent.CommandExpert.ScpiNet.Ag90x0_SA_A_17_05;
using Ivi.Visa;
using System;
using System.Collections.Generic;
using System.Globalization;
using System.Linq;
using System.Threading;

namespace FM13RD1618CalibrationApp
{
    /// <summary>
    /// X 系列频谱仪作为功率计（N9000A / N9030B 共用 Ag90x0_SA CommandExpert SCPI.NET + VISA 驱动，
    /// 型号仅用于 IDN 识别与显示，与 FM446 校准工具 SpectrumMeter 同一方式）。
    /// 测量方式与参考工具一致：Marker1 峰值自动搜索 → 校验峰值频率（±0.01MHz）→ 读 Marker Y（dBm），
    /// 取 3 次测量的 2/3 分位值。线损补偿说明：
    ///  · 参考电平 RLEVel = 35dB − 线损（仪器端口最大电平预置，随 ini LineLoss 变化）；
    ///  · Marker 读数为仪器端口功率，模组实际输出 = 读数 + LineLoss（由上层 MeasureOnce 统一叠加）。
    /// 锁频影响：SetFrequency 只记录目标中心频率；实际配置（CENT/SPAN 1MHz/RBW 5kHz/RLEVel + 100ms 等一次扫描）
    /// 在测量前且仅当中心频率变化（>0.01MHz）时执行，避免每轮重复配置拖慢校准。
    /// </summary>
    public class N9030BInstrument : IInstrument
    {
        private readonly object _lock = new object();
        private readonly EventLog _log;
        private readonly string _model;     // N9000A / N9030B（IDN 匹配与显示用）
        private Ag90x0_SA _sa;
        private string _resource;
        private double _targetMHz;  // SetFrequency 设定的目标中心频率
        private double _centerMHz;  // 仪器当前已配置的中心频率（变化时才重配）

        public N9030BInstrument(EventLog log) : this("N9030B", log) { }
        public N9030BInstrument(string model, EventLog log) { _model = model; _log = log; }

        public bool IsConnected { get { lock (_lock) return _sa != null; } }
        public string DisplayName => _model + " 频谱仪";
        public string Address => _resource;

        /* 线损（dB）：RefLevel = 35 − 线损；测量补偿由上层统一叠加 */
        private static double LineLossDb()
        {
            try
            {
                var s = new AppSettings();
                return double.TryParse(s.Get("Meter", "LineLoss", "30"), NumberStyles.Float, CultureInfo.InvariantCulture, out var v) ? v : 30.0;
            }
            catch { return 30.0; }
        }

        /// <summary>频谱仪幅度刻度/格（dB，ini [Meter] SaScaleDb，默认 5；0=不下发保持仪器现状）。
        /// 指令 :DISPlay:WINDow[1]:TRACe[1]:Y[:SCALe]:PDIVision（Keysight X 系列，与 N9320B/X-Series 编程手册一致）</summary>
        private static double SaScaleDb()
        {
            try
            {
                var s = new AppSettings();
                return double.TryParse(s.Get("Meter", "SaScaleDb", "5"), NumberStyles.Float, CultureInfo.InvariantCulture, out var v) ? v : 5.0;
            }
            catch { return 5.0; }
        }

        public List<string> Discover()
        {
            try { return GlobalResourceManager.Find().ToList(); }
            catch (Exception ex)
            {
                _log.Push("meter", "-", "-", "VISA 枚举失败: " + ex.Message);
                return new List<string>();
            }
        }

        /// <summary>发现 + IDN 探测：仅返回与配置型号匹配的 X 系列频谱仪（N9000A / N9030B）。
        /// 探测会话 try/finally 断开，防止 IDN 抛异常时泄漏 VISA 会话。</summary>
        public List<string> DiscoverSpectrumAnalyzers()
        {
            var result = new List<string>();
            foreach (var r in Discover())
            {
                Ag90x0_SA m = null;
                try
                {
                    m = new Ag90x0_SA(r);
                    m.Transport.DefaultTimeout.Set(3000);
                    m.SCPI.IDN.Query(out string idn);
                    if (!string.IsNullOrWhiteSpace(idn) && idn.IndexOf(_model, StringComparison.OrdinalIgnoreCase) >= 0)
                    {
                        result.Add(r);
                        _log.Push("meter", "-", "-", "发现频谱仪: " + r + "  (" + idn.Trim() + ")");
                    }
                }
                catch { /* 非频谱仪或不可达 */ }
                finally
                {
                    try { m?.Disconnect(); } catch { }
                }
            }
            return result;
        }

        public bool Connect(string address)
        {
            lock (_lock)
            {
                Ag90x0_SA sa = null;
                try
                {
                    Disconnect();
                    sa = new Ag90x0_SA(address);
                    sa.Transport.DefaultTimeout.Set(3000);
                    sa.SCPI.IDN.QueryTimeout = 10000;
                    sa.SCPI.IDN.Query(out string idn);
                    if (string.IsNullOrWhiteSpace(idn)) throw new InstrumentException("设备无响应（IDN 为空）");
                    // 系统复位 + Marker1 峰值自动搜索配置（与参考工具一致）
                    sa.SCPI.SYSTem.PRESet.Command();
                    sa.SCPI.CALCulate.MARKer.PEAK.EXCursion.STATe.Command(1u, false); // 关闭峰值捕捉阈值迟滞
                    sa.SCPI.CALCulate.MARKer.PEAK.THReshold.Command(1u, -20D);         // 峰值捕捉阈值
                    sa.SCPI.CALCulate.MARKer.MAXimum.Command(1u);                       // 打开 Marker1 并置于峰值
                    sa.SCPI.CALCulate.MARKer.CPSearch.STATe.Command(1u, true);          // Marker1 自动搜索峰值
                    _sa = sa; sa = null;   // 已接管：catch 不再重复断开
                    _resource = address;
                    _centerMHz = 0; // 连接后首次测量前必须配置
                    _log.Push("meter", "-", "-", _model + " 已连接: " + address + "  (" + idn.Trim() + ")");
                    return true;
                }
                catch (Exception ex)
                {
                    // 配置命令中途抛异常时清理本地半连接会话（Disconnect 只清旧的 _sa，局部 sa 会泄漏）
                    try { sa?.Disconnect(); } catch { }
                    _sa = null;
                    _log.Push("meter", "-", "-", _model + " 连接失败（" + address + "）: " + ex.Message);
                    return false;
                }
            }
        }

        public void Disconnect()
        {
            lock (_lock)
            {
                try { _sa?.Disconnect(); } catch { }
                _sa = null;
            }
        }

        /// <summary>设置测量频率（Hz）：记录目标中心频率，测量前且变化时才重配仪器</summary>
        public void SetFrequency(double hz)
        {
            lock (_lock) _targetMHz = hz / 1e6;
        }

        /// <summary>配置频谱仪测量参数（与参考工具一致）：CENT=目标频率、SPAN 1MHz、RBW 5kHz、RLEVel=35−线损、PDIV=刻度/格</summary>
        private void Configure(double freqMHz)
        {
            _sa.SCPI.SENSe.FREQuency.CENTer.Command(freqMHz * 1e6);
            _sa.SCPI.SENSe.FREQuency.SPAN.Command(1000000D);
            _sa.SCPI.SENSe.BWIDth.RESolution.Command(5000D);
            double rl = 35D - LineLossDb();
            if (rl < -10D) rl = -10D;
            _sa.SCPI.DISPlay.WINDow.TRACe.Y.SCALe.RLEVel.Command(1u, rl);
            double pdiv = SaScaleDb();   // 幅度刻度/格（默认 5dB；0=不下发）
            string pdivNote = "默认";
            if (pdiv > 0)
            {
                _sa.SCPI.DISPlay.WINDow.TRACe.Y.SCALe.PDIVision.Command(1u, pdiv);
                pdivNote = pdiv.ToString("0.##", CultureInfo.InvariantCulture) + "dB";
            }
            Thread.Sleep(100); // 等待重新完成一次扫描
            _centerMHz = freqMHz;
            _log.Push("meter", "-", "-", _model + " 配置：CENT " + freqMHz.ToString("0.###", CultureInfo.InvariantCulture) +
                "MHz，SPAN 1MHz，RBW 5kHz，RLEVel " + rl.ToString("0.#", CultureInfo.InvariantCulture) + "dBm（35−线损），刻度/格 " + pdivNote);
        }

        /// <summary>功率测量：峰值搜索 → 校验 Marker 频率（±0.01MHz）→ 读 Marker Y，3 次取 2/3 分位。
        /// 返回仪器端口功率（dBm，未加线损；上层 MeasureOnce 统一 +LineLoss 还原模组实际输出）。</summary>
        public double Measure()
        {
            lock (_lock)
            {
                if (_sa == null) throw new InstrumentException(_model + " 未连接");
                if (_targetMHz <= 0.01)
                    throw new InstrumentException(_model + " 未设置测量频率（SetFrequency 未调用），无法定位载波峰值");
                // 仅在中心频率变化时重新配置（含 100ms 扫描等待）
                if (Math.Abs(_centerMHz - _targetMHz) > 0.01) Configure(_targetMHz);
                var total = new double[3];
                for (int i = 0; i < 3; i++)
                {
                    double fx = 0;
                    _sa.SCPI.CALCulate.MARKer.X.CENTer.QueryTimeout = 10000;
                    _sa.SCPI.CALCulate.MARKer.X.CENTer.Query(1u, out fx);
                    if (fx < (_targetMHz - 0.01) * 1e6 || fx > (_targetMHz + 0.01) * 1e6)
                        throw new InstrumentException("峰值频率偏移：应为 " + _targetMHz.ToString("0.###", CultureInfo.InvariantCulture) +
                            "MHz，实际 " + (fx / 1e6).ToString("0.###", CultureInfo.InvariantCulture) + "MHz（信号异常或无载波）");
                    double y = 0;
                    _sa.SCPI.CALCulate.MARKer.Y.QueryTimeout = 10000;
                    _sa.SCPI.CALCulate.MARKer.Y.Query(1u, out y);
                    total[i] = y;
                }
                Array.Sort(total);
                return total[2]; // 与参考工具一致：cnt=3 取 2/3 分位（total[cnt*2/3]）
            }
        }

        /* 通信测试：未连接则自动发现连接，然后 *IDN? 验证 */
        public bool PingTest(out string detail)
        {
            lock (_lock)
            {
                detail = "";
                try
                {
                    if (_sa == null)
                    {
                        var list = DiscoverSpectrumAnalyzers();
                        if (list.Count == 0) { detail = "未发现 " + _model + " 设备"; return false; }
                        if (!Connect(list[0])) { detail = "连接失败: " + list[0]; return false; }
                    }
                    _sa.SCPI.IDN.QueryTimeout = 3000;
                    _sa.SCPI.IDN.Query(out string idn);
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
                try
                {
                    if (_sa == null) return "未连接";
                    _sa.SCPI.IDN.QueryTimeout = 3000;
                    _sa.SCPI.IDN.Query(out string idn);
                    return (idn ?? "").Trim();
                }
                catch { return "已连接"; }
            }
        }
    }
}
