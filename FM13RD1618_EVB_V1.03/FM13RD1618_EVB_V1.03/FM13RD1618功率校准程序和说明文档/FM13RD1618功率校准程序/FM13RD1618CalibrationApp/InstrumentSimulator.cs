using System;
using System.Collections.Generic;

namespace FM13RD1618CalibrationApp
{
    /// <summary>
    /// 功率计模拟器：无硬件时开发/演示；Measure 返回目标附近的模拟读数
    /// </summary>
    public class InstrumentSimulator : IInstrument
    {
        private readonly EventLog _log;
        private readonly Random _rnd = new Random();
        private bool _connected;
        private double _freqHz;
        public double LastTarget { get; set; } = 20; // 最近一次期望值（由校准流程设置）

        public InstrumentSimulator(EventLog log) { _log = log; }
        public bool IsConnected => _connected;
        public string DisplayName => "模拟功率计";
        public string Address => "SIM::N1911A::0";

        public List<string> Discover() => new List<string> { "SIM::N1911A::0" };

        public bool Connect(string address)
        {
            _connected = true;
            _log.Push("meter", "-", "-", "模拟功率计已连接");
            return true;
        }

        public void Disconnect() { _connected = false; }

        public double Measure()
        {
            if (!_connected) throw new InstrumentException("功率计未连接");
            var v = LastTarget + (_rnd.NextDouble() * 0.4 - 0.2);
            _log.Push("meter", "rx", "+" + v.ToString("E8"), "读数 " + v.ToString("F2") + " dBm（模拟）");
            return v;
        }

        public void SetFrequency(double hz) { _freqHz = hz; }

        public bool PingTest(out string detail)
        {
            detail = "模拟功率计正常（IDN: KEYSIGHT TECHNOLOGIES,N1911A,SIM）";
            return true;
        }

        public string Info() => "模拟 N1911A（无硬件调试）";
    }
}
