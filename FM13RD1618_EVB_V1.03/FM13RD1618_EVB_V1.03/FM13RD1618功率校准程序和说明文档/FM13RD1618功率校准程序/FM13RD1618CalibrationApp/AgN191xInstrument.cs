using Agilent.CommandExpert.ScpiNet.AgN191x_A_05_09;
using Ivi.Visa;
using System;
using System.Collections.Generic;
using System.Linq;
using System.Threading.Tasks;

namespace FM13RD1618CalibrationApp
{
    /// <summary>
    /// N1911A 功率计真实驱动（AgN191x CommandExpert SCPI.NET + VISA）
    /// 复用 N1911A 功率计测试工具的已验证连接/测量模式
    /// </summary>
    public class AgN191xInstrument : IInstrument
    {
        private readonly object _lock = new object();
        private readonly EventLog _log;
        private AgN191x _meter;
        private string _resource;

        public AgN191xInstrument(EventLog log) { _log = log; }
        public bool IsConnected { get { lock (_lock) return _meter != null; } }
        public string DisplayName => "N1911A 功率计";
        public string Address => _resource;

        public List<string> Discover()
        {
            try
            {
                return GlobalResourceManager.Find().ToList();
            }
            catch (Exception ex)
            {
                _log.Push("meter", "-", "-", "VISA 枚举失败: " + ex.Message);
                return new List<string>();
            }
        }

        /// <summary>发现 + IDN 探测：仅返回功率计类设备（N1911/N1912）。
        /// 探测会话必须 try/finally 断开：IDN 抛异常时直接 return 会泄漏 VISA 会话，
        /// 反复「发现」会耗尽 VISA 句柄。</summary>
        public List<string> DiscoverPowerMeters()
        {
            var result = new List<string>();
            foreach (var r in Discover())
            {
                AgN191x m = null;
                try
                {
                    m = new AgN191x(r);
                    m.Transport.DefaultTimeout.Set(3000);
                    m.SCPI.IDN.Query(out string idn);
                    if (!string.IsNullOrWhiteSpace(idn) &&
                        (idn.IndexOf("N1911", StringComparison.OrdinalIgnoreCase) >= 0 ||
                         idn.IndexOf("N1912", StringComparison.OrdinalIgnoreCase) >= 0))
                    {
                        result.Add(r);
                        _log.Push("meter", "-", "-", "发现功率计: " + r + "  (" + idn.Trim() + ")");
                    }
                }
                catch { /* 非功率计或不可达 */ }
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
                try
                {
                    Disconnect();
                    _resource = address;
                    _meter = new AgN191x(address);
                    _meter.Transport.DefaultTimeout.Set(10000);
                    try { _meter.Transport.ErrorQueryBehavior.Set("Never"); } catch { }
                    _meter.SCPI.IDN.QueryTimeout = 10000;
                    _meter.SCPI.IDN.Query(out string idn);
                    if (string.IsNullOrWhiteSpace(idn))
                        throw new InstrumentException("设备无响应（IDN 为空）");
                    try { _meter.Transport.Command.Invoke("*CLS"); } catch { }
                    _log.Push("meter", "-", "-", "N1911A 已连接: " + address + "  " + idn.Trim());
                    return true;
                }
                catch (Exception ex)
                {
                    _log.Push("meter", "-", "-", "N1911A 连接失败: " + ex.Message);
                    Cleanup();
                    return false;
                }
            }
        }

        public void Disconnect()
        {
            lock (_lock) Cleanup();
        }

        private void Cleanup()
        {
            try { _meter?.Disconnect(); } catch { }
            _meter = null;
        }

        public double Measure()
        {
            lock (_lock)
            {
                if (_meter == null) throw new InstrumentException("功率计未连接");
                try
                {
                    _meter.SCPI.FETCh.SCALar.POWer.AC.QueryAsciiRealTimeout = 10000;
                    _meter.SCPI.FETCh.SCALar.POWer.AC.QueryAsciiReal(null, null, null, null, out double[] values);
                    if (values == null || values.Length == 0)
                        throw new InstrumentException("读数返回空");
                    double v = values[0];
                    // Keysight 仪器以 9.91E+37 作为过载/量程无效哨兵值：透传会污染中值/斜率/报告，
                    // 必须按测量失败处理
                    if (double.IsNaN(v) || double.IsInfinity(v) || Math.Abs(v) > 1e10)
                        throw new InstrumentException("功率计读数无效（过载/量程异常）: " + v.ToString("E2"));
                    return v;
                }
                catch (InstrumentException) { throw; }
                catch (Exception ex)
                {
                    throw new InstrumentException("功率计测量失败: " + ex.Message, ex);
                }
            }
        }

        /* 设置测量频率（SENS:FREQ:CW），使功率计按校准频率测量 */
        public void SetFrequency(double hz)
        {
            lock (_lock)
            {
                var meter = _meter;
                if (meter == null) return;
                // SCPI 命令无内置超时，用 Task+Wait 强制 3 秒超时，避免真实设备无响应时阻塞整个标定/校准流程。
                // 捕获局部 meter：超时后孤儿任务继续执行，若期间 Disconnect 置空字段，lambda 再读 _meter 会 NRE
                var t = Task.Run(() => meter.SCPI.SENSe.FREQuency.CW.Command(null, hz));
                if (!t.Wait(3000))
                    throw new InstrumentException("设置测量频率超时（3s）");
                try { t.GetAwaiter().GetResult(); }
                catch (Exception ex) { throw new InstrumentException("设置测量频率失败: " + ex.Message, ex); }
            }
        }

        /* 通信测试：未连接则自动发现连接，然后查询 IDN 验证。
           全程持锁：锁外读写 _meter 会与 Connect/Disconnect 并发，对已释放会话调用导致误报"通信异常"
           （Monitor 可重入，内部调用 DiscoverPowerMeters/Connect 安全） */
        public bool PingTest(out string detail)
        {
            lock (_lock)
            {
                try
                {
                    if (_meter == null)
                    {
                        var list = DiscoverPowerMeters();
                        if (list.Count == 0) { detail = "未发现可用的 N1911A 功率计（VISA 枚举无功率计）"; return false; }
                        if (!Connect(list[0])) { detail = "连接失败: " + list[0]; return false; }
                    }
                    string idn;
                    _meter.SCPI.IDN.QueryTimeout = 3000;
                    _meter.SCPI.IDN.Query(out idn);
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
                if (_meter == null) return "未连接";
                try
                {
                    _meter.SCPI.IDN.Query(out string idn);
                    return idn?.Trim() ?? _resource;
                }
                catch { return _resource; }
            }
        }
    }
}
