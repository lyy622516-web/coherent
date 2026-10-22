using System;
using System.Collections.Generic;

namespace FM13RD1618CalibrationApp
{
    /// <summary>
    /// 功率计抽象接口：N1911A / X 系列频谱仪(N9000A/N9030B) / OWON 频谱仪 / 模拟器 多实现。
    /// 仪器只走 USB（VISA）连接；串口专用于 UHF 读写器。
    /// </summary>
    public interface IInstrument
    {
        bool IsConnected { get; }
        string DisplayName { get; }
        string Address { get; }
        /// <summary>发现可用设备地址列表（VISA 枚举 + IDN 探测，按实现类型过滤）</summary>
        List<string> Discover();
        bool Connect(string address);
        void Disconnect();
        /// <summary>单次测量，返回 dBm（线损补偿由调用方叠加）</summary>
        double Measure();
        /// <summary>设置测量频率（Hz），功率计按校准频率测量；不支持的实现可忽略</summary>
        void SetFrequency(double hz);
        /// <summary>通信测试：返回是否正常并给出详情</summary>
        bool PingTest(out string detail);
        string Info();
    }

    public class InstrumentException : Exception
    {
        public InstrumentException(string msg) : base(msg) { }
        public InstrumentException(string msg, Exception inner) : base(msg, inner) { }
    }

    /// <summary>
    /// 功率计工厂：按 ini [Meter] Type 创建实现（与 FM446 校准工具一致的包含式匹配）。
    /// 支持类型：N1911A=功率计；N9000A/N9030B=X 系列频谱仪；XSA815/NSA815/OWON=利利普频谱仪
    /// （XSA805/810/815/825 全系列均可识别）；Sim=模拟器。未识别类型回退 N1911A。
    /// 仪器均为 USB（VISA）连接，串口专用于 UHF 读写器。
    /// </summary>
    public static class InstrumentManager
    {
        public static IInstrument Create(string type, EventLog log)
        {
            string t = (type ?? "").Trim().ToUpperInvariant();
            if (t.Contains("N9000A")) return new N9030BInstrument("N9000A", log);
            if (t.Contains("N9030")) return new N9030BInstrument("N9030B", log);
            if (t.Contains("OWON") || t.Contains("XSA") || t.Contains("NSA"))
                return new OwonSpectrumInstrument((type ?? "XSA815").Split(';')[0].Trim(), log);
            switch (t)
            {
                case "SIM":
                case "模拟器":
                    return new InstrumentSimulator(log);
                default:
                    return new AgN191xInstrument(log);   // N1911A（默认）及未识别类型
            }
        }
    }
}
