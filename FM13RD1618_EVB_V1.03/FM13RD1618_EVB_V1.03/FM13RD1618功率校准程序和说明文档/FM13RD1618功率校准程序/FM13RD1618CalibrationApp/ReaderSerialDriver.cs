using System;
using System.IO.Ports;
using System.Threading;

namespace FM13RD1618CalibrationApp
{
    /// <summary>
    /// UHF 读写器真实串口驱动（FM8418 新协议）：RegRead/RegWrite、锁频、CW、Reset
    /// 发送请求帧 → 同步读取响应帧（STX..ETX + BCC 校验）→ 解析 STA/DATA
    /// </summary>
    public class ReaderSerialDriver : IDisposable
    {
        private readonly EventLog _log;
        private SerialPort _port;
        private readonly object _ioLock = new object();
        public bool IsOpen => _port != null && _port.IsOpen;
        public string ComName { get; private set; }
        public int Baud { get; private set; }

        public ReaderSerialDriver(EventLog log) { _log = log; }

        public bool Open(string com, int baud, int timeoutMs = 1000)
        {
            try
            {
                Close();
                var p = new SerialPort(com, baud, Parity.None, 8, StopBits.One)
                {
                    ReadTimeout = timeoutMs,
                    WriteTimeout = timeoutMs
                };
                p.Open();
                p.DiscardInBuffer();
                _port = p;
                ComName = com; Baud = baud;
                _log.Push("reader", "-", "-", "读写器串口已连接 " + com + " @" + baud);
                return true;
            }
            catch (Exception ex)
            {
                _log.Push("reader", "-", "-", "读写器串口打开失败: " + ex.Message);
                return false;
            }
        }

        public void Close()
        {
            try { _port?.Close(); } catch { }
            try { _port?.Dispose(); } catch { }
            _port = null;
        }

        /// <summary>强制关闭串口，中断阻塞中的 ReadByte（用于停止标定/校准）</summary>
        public void Interrupt() => Close();

        /* 通信测试：发单字节 0x10，等待回复 0x10（FM8418 系列握手） */
        public bool Ping(int timeoutMs = 1500)
        {
            lock (_ioLock)
            {
                if (!IsOpen) return false;
                try
                {
                    _port.DiscardInBuffer();
                    _port.WriteTimeout = timeoutMs;
                    _port.ReadTimeout = timeoutMs;
                    _port.Write(new byte[] { 0x10 }, 0, 1);
                    int b = _port.ReadByte();
                    return b == 0x10;
                }
                catch { return false; }
            }
        }

        /* ---------------- 指令封装 ---------------- */

        public bool RegWrite(byte regType, uint addr, uint val)
        {
            var data = new byte[] { (byte)addr, (byte)(addr >> 8), (byte)(addr >> 16), 0x00, (byte)val, (byte)(val >> 8), (byte)(val >> 16), (byte)(val >> 24) };
            var ok = SendReceive(ReaderProtocol.BuildCommand(0x05, 0x52, 0x00, regType, data),
                "RegWrite " + RegName(regType) + " 0x" + addr.ToString("X4") + " = 0x" + val.ToString("X8"));
            // OEM 写后自动回读校验
            if (ok && regType == ReaderProtocol.P0_OEM) ok = RegRead(regType, addr, out _);
            return ok;
        }

        /// <summary>读寄存器：偶发应答帧截断/超时时自动重试一次（现场实测 RegRead 有约 1/几 概率回短帧）</summary>
        public bool RegRead(byte regType, uint addr, out uint val)
        {
            if (TryRegRead(regType, addr, out val)) return true;
            _log.Push("reader", "-", "-", "RegRead 首次失败，重试一次（" + RegName(regType) + " 0x" + addr.ToString("X4") + "）");
            return TryRegRead(regType, addr, out val);
        }

        private bool TryRegRead(byte regType, uint addr, out uint val)
        {
            val = 0;
            var data = new byte[] { (byte)addr, (byte)(addr >> 8), (byte)(addr >> 16), 0x00 };
            var resp = SendReceiveRaw(ReaderProtocol.BuildCommand(0x05, 0x51, 0x00, regType, data),
                "RegRead " + RegName(regType) + " 0x" + addr.ToString("X4"));
            if (resp == null) return false;
            if (!ReaderProtocol.TryParse(resp, out _, out _, out _, out var sta, out var rd)) return false;
            if (sta != 0x00) { _log.Push("reader", "-", "-", "RegRead 状态异常 STA=0x" + sta.ToString("X2")); return false; }
            if (rd.Length >= 4) val = (uint)(rd[0] | (rd[1] << 8) | (rd[2] << 16) | (rd[3] << 24));
            return true;
        }

        /// <summary>锁频：HOST 0x010A=频率kHz → 0x0108=0x0101 → 0xF000=0x27（Program.cs 已验证序列）</summary>
        public bool LockFrequency(uint khz)
        {
            if (!RegWrite(ReaderProtocol.P0_HOST, 0x010A, khz)) return false;
            if (!RegWrite(ReaderProtocol.P0_HOST, 0x0108, 0x0101)) return false;
            return RegWrite(ReaderProtocol.P0_HOST, 0xF000, 0x27);
        }

        /// <summary>CW 控制：协议帧写 HOST 0xF000——开场=0x0A，关场=0x18（均有应答可校验）</summary>
        public bool SetCW(bool on)
        {
            return RegWrite(ReaderProtocol.P0_HOST, 0xF000u, on ? 0x0Au : 0x18u);
        }

        /* ---------------- 功率指令路径（校准验证用，与原厂工具同口径）----------------
           依据 Bus Hound 抓包 + FM8418JFM 协议 V3.06：
           锁频 = SetFixFreq(0x5B) 单帧（立即起效，下电不保存）；
           天线通道 = HOST 0x0113；发射功率 = HOST 0x0114 ← dBm×10（300=30.0dBm）；
           CW 开场 = HST_CMD(0xF000) ← 0x17（原厂码，区别于校准写寄存器路径的 0x0A）；关场 = 0x18。 */

        /// <summary>设置固定频率（SetFixFreq 0x5B，协议 3.4.9）：频段固定 FCC(0)，
        /// Data = 频段 + 0x00(设置固定频率) + 频率 kHz（32bit 小端）。立即起效，下电不保存。</summary>
        public bool SetFixFreq(uint khz)
        {
            var data = new byte[] { 0x00, 0x00, (byte)khz, (byte)(khz >> 8), (byte)(khz >> 16), (byte)(khz >> 24) };
            return SendReceive(ReaderProtocol.BuildCommand(0x05, 0x5B, 0x00, 0x00, data),
                "SetFixFreq(0x5B) FCC " + khz + " kHz");
        }

        /// <summary>天线通道设置（HOST 0x0113 ← 通道号，0=通道0）</summary>
        public bool SetAntChannel(byte ch)
        {
            return RegWrite(ReaderProtocol.P0_HOST, 0x0113u, ch);
        }

        /// <summary>发射功率设置（HOST 0x0114 ← dBm×10，如 300=30.0dBm；走模组 OEM 功率表）</summary>
        public bool SetTxPower(uint dbm10)
        {
            return RegWrite(ReaderProtocol.P0_HOST, 0x0114u, dbm10);
        }

        /// <summary>功率指令路径 CW 控制（原厂工具码）：开场 HST_CMD←0x17，关场 HST_CMD←0x18</summary>
        public bool SetCwOem(bool on)
        {
            return RegWrite(ReaderProtocol.P0_HOST, 0xF000u, on ? 0x17u : 0x18u);
        }

        /// <summary>程序复位：CLA=0x00 INS=0x0C P0=0x00</summary>
        public bool Reset()
        {
            return SendReceive(ReaderProtocol.BuildCommand(0x00, 0x0C, 0x00, 0x00, null), "Reset(0x0C)");
        }

        /// <summary>OEM 镜像备份：CLA=0x05 INS=0x53 DATA[0]=0</summary>
        public bool OemBackup()
        {
            return SendReceive(ReaderProtocol.BuildCommand(0x05, 0x53, 0x00, 0x00, new byte[] { 0x00 }), "OEM 镜像备份(0x53)");
        }

        /* ---------------- 收发核心 ---------------- */

        private bool SendReceive(byte[] cmd, string desc)
        {
            var resp = SendReceiveRaw(cmd, desc);
            if (resp == null) return false;
            if (!ReaderProtocol.TryParse(resp, out _, out _, out _, out var sta, out _)) return false;
            if (sta != 0x00)
            {
                _log.Push("reader", "-", "-", desc + " 状态异常 STA=0x" + sta.ToString("X2"));
                return false;
            }
            return true;
        }

        private byte[] SendReceiveRaw(byte[] cmd, string desc)
        {
            lock (_ioLock)
            {
                if (_port == null || !_port.IsOpen) { _log.Push("reader", "-", "-", "读写器未连接"); return null; }
                try
                {
                    _log.Push("reader", "tx", ReaderProtocol.Hex(cmd), desc);
                    _port.DiscardInBuffer();
                    _port.Write(cmd, 0, cmd.Length);

                    // 读取响应帧：STX | SEQn | VER | LEN(2B 低前) | body(LEN) | BCC | ETX。
                    // 必须按 LEN 定长收帧——DATA 中可能出现 0x03（如寄存器值低字节），
                    // 以「首个 ETX」截断会把含 0x03 数据的帧提前截断导致解析必败（现场 RegRead 偶发短帧的根源）；
                    // STX 之前的线路噪声字节直接丢弃，保证帧从 buf[0] 对齐。
                    var buf = new System.Collections.Generic.List<byte>(64);
                    byte[] frame = null;
                    bool haveStx = false;
                    for (int i = 0; i < 2048; i++)
                    {
                        int b = _port.ReadByte();
                        if (b < 0) break;
                        if (!haveStx)
                        {
                            if (b == ReaderProtocol.STX) { haveStx = true; buf.Add((byte)b); }
                            continue;
                        }
                        buf.Add((byte)b);
                        if (buf.Count >= 5)
                        {
                            int len = buf[3] | (buf[4] << 8);
                            int total = len + 7;
                            if (len < 4 || total > 1024)
                            {
                                _log.Push("reader", "-", "-", "响应帧 LEN 非法: " + len);
                                return null;
                            }
                            if (buf.Count >= total)
                            {
                                if (buf[total - 1] != ReaderProtocol.ETX)
                                {
                                    _log.Push("reader", "-", "-", "响应帧尾非 ETX（帧对齐失败）");
                                    return null;
                                }
                                frame = new byte[total];
                                buf.CopyTo(0, frame, 0, total);
                                break;
                            }
                        }
                    }
                    if (frame == null) { _log.Push("reader", "-", "-", "响应超时/无帧"); return null; }
                    _log.Push("reader", "rx", ReaderProtocol.Hex(frame), "应答");
                    return frame;
                }
                catch (TimeoutException)
                {
                    _log.Push("reader", "-", "-", "响应超时（" + desc + "）");
                    return null;
                }
                catch (Exception ex)
                {
                    _log.Push("reader", "-", "-", "串口通信异常: " + ex.Message);
                    return null;
                }
            }
        }

        private static string RegName(byte t) => t == 0 ? "RFID" : t == 1 ? "HOST" : t == 2 ? "OEM" : "RFU";

        public void Dispose() => Close();
    }
}
