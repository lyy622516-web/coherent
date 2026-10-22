using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;

namespace FM13RD1618CalibrationApp
{
    /// <summary>
    /// FM8418 新协议帧编解码（请求/响应）
    /// 帧格式：STX | SEQn | VER | LEN(2B 低字节在前) | CLA | INS | PID | P0/STA | DATA | BCC | ETX
    /// BCC = SEQn ⊕ Data[0] ⊕ … ⊕ Data[n-1]（不含 STX/BCC/ETX）
    /// </summary>
    public static class ReaderProtocol
    {
        public const byte STX = 0x02;
        public const byte ETX = 0x03;
        public const byte VER = 0x01;

        public static byte Bcc(byte[] buf)
        {
            byte c = 0;
            for (int i = 1; i < buf.Length - 2; i++) c ^= buf[i];
            return c;
        }

        /// <summary>构造请求帧：02 | SEQn(0x00) | 01 | LEN(低字节在前) | CLA | INS | PID | P0 | DATA | BCC | 03</summary>
        public static byte[] BuildCommand(byte cla, byte ins, byte pid, byte p0, byte[] data)
        {
            var body = new byte[4 + (data?.Length ?? 0)];
            body[0] = cla; body[1] = ins; body[2] = pid; body[3] = p0;
            if (data != null) Array.Copy(data, 0, body, 4, data.Length);
            return Wrap(body);
        }

        /// <summary>构造响应帧（模拟器用）：02 | SEQn | 01 | LEN | CLA | INS | PID | STA | DATA | BCC | 03</summary>
        public static byte[] BuildResponse(byte cla, byte ins, byte pid, byte sta, byte[] data)
        {
            var body = new byte[4 + (data?.Length ?? 0)];
            body[0] = cla; body[1] = ins; body[2] = pid; body[3] = sta;
            if (data != null) Array.Copy(data, 0, body, 4, data.Length);
            return Wrap(body);
        }

        private static byte[] Wrap(byte[] body)
        {
            var buf = new byte[body.Length + 7]; // STX+SEQN+VER+LEN×2 + body + BCC+ETX
            buf[0] = STX; buf[1] = 0x00; buf[2] = VER;
            buf[3] = (byte)(body.Length & 0xFF); buf[4] = (byte)((body.Length >> 8) & 0xFF);
            Array.Copy(body, 0, buf, 5, body.Length);
            buf[buf.Length - 2] = Bcc(buf);
            buf[buf.Length - 1] = ETX;
            return buf;
        }

        public static string Hex(byte[] buf) => string.Join(" ", buf.Select(b => b.ToString("X2")));

        /// <summary>解析响应帧：返回 CLA(bit7 置位)、INS、PID、STA、DATA；校验 STX/ETX/BCC/LEN</summary>
        public static bool TryParse(byte[] buf, out byte cla, out byte ins, out byte pid, out byte sta, out byte[] data)
        {
            cla = ins = pid = sta = 0; data = null;
            if (buf == null || buf.Length < 9 || buf[0] != STX || buf[buf.Length - 1] != ETX) return false;
            if (Bcc(buf) != buf[buf.Length - 2]) return false;
            int len = buf[3] | (buf[4] << 8);
            if (len < 4) return false;               // body 至少含 CLA/INS/PID/STA 4 字节（畸形短帧防负长度数组）
            if (len + 7 != buf.Length) return false; // 5 头 + len(body) + BCC + ETX
            cla = buf[5]; ins = buf[6]; pid = buf[7]; sta = buf[8];
            data = new byte[len - 4];
            if (data.Length > 0) Array.Copy(buf, 9, data, 0, data.Length);
            return true;
        }

        /// <summary>寄存器类型（P0）</summary>
        public const byte P0_RFID = 0x00, P0_HOST = 0x01, P0_OEM = 0x02;

        /// <summary>内置自检：与 Program.cs 已验证字节流逐一比对</summary>
        public static List<string> SelfTest()
        {
            var result = new List<string>();
            try
            {
                // 写 HOST 0x010A = 915250 kHz（Program.cs 示例：02 00 01 0C 00 05 52 00 01 0A 01 00 00 32 F7 0D 00 BCC 03）
                var cmd = BuildCommand(0x05, 0x52, 0x00, P0_HOST,
                    new byte[] { 0x0A, 0x01, 0x00, 0x00, 0x32, 0xF7, 0x0D, 0x00 });
                result.Add("锁频写帧: " + Hex(cmd));
                Assert(cmd[0] == STX && cmd[cmd.Length - 1] == ETX, "STX/ETX");
                Assert(cmd.Length == 19, "帧长=19（5 头 + 12 body + 2 尾）");
                Assert(cmd[3] == 0x0C && cmd[4] == 0x00, "LEN");
                Assert(cmd[15] == 0x0D && cmd[16] == 0x00, "DATA 末字节未被覆盖");
                Assert(Bcc(cmd) == 0x98, "BCC（期望 0x98）");

                // 响应解析
                var resp = BuildResponse(0x85, 0x52, 0x00, 0x00, new byte[] { 0x12, 0x34, 0x56, 0x78 });
                Assert(TryParse(resp, out var cla, out var ins, out var pid, out var sta, out var data), "响应解析");
                Assert(ins == 0x52 && sta == 0x00 && data.Length == 4 && data[0] == 0x12 && data[3] == 0x78, "响应内容");

                // 读 RFID 0x0C44：02 00 01 08 00 05 51 00 00 44 0C 00 00 BCC 03
                var rd = BuildCommand(0x05, 0x51, 0x00, P0_RFID, new byte[] { 0x44, 0x0C, 0x00, 0x00 });
                result.Add("读寄存器帧: " + Hex(rd));
                Assert(rd[3] == 0x08, "读帧 LEN=8");

                // CW 开场帧：HOST 0xF000=0x0A（数据段 = 地址00 F0 00 00 + 值0A 00 00 00）
                var cwOn = BuildCommand(0x05, 0x52, 0x00, P0_HOST, new byte[] { 0x00, 0xF0, 0x00, 0x00, 0x0A, 0x00, 0x00, 0x00 });
                result.Add("CW 开场帧: " + Hex(cwOn));
                Assert(cwOn[10] == 0xF0 && cwOn[13] == 0x0A, "CW 开场 = HOST 0xF000 写 0x0A");

                // 两阶段逼近算法冒烟（纯计算，不碰硬件）：FIR 窗口 [0x20,0x60]（增益 18~40，×10dB），工作重心 0x44=31
                var st = SimulationService.StepToward((0, 0, 15, 0x44), 50, -20, 0x20, 0x60); // 残差+5dB 超出 FIR 可达 → Phase B：RES 升 2 档、FIR 保持重心
                result.Add("ST1 → s=" + st.s + " l=" + st.l + " r=" + st.r + " f=0x" + st.f.ToString("X2"));
                Assert(st.r == 13 && st.f == 0x44, "Phase B：RES 优先换档（15→13），FIR 保持重心 0x44");
                var st2 = SimulationService.StepToward(st, -100, -20, 0x20, 0x60); // -10dB：RES 降档至边界，LPF/SCDAC 表无可缩小档
                Assert(st2.r == 15, "Phase B 反向：RES 降至边界 15");
                var st3 = SimulationService.StepToward((3, 3, 0, 0x44), 30, -20, 0x20, 0x60); // 模拟全开+残差超 FIR 窗 → 无可调手段（组合不变）
                Assert(st3.s == 3 && st3.l == 3 && st3.r == 0 && st3.f == 0x44, "全边界时组合不变（取最接近点）");
                var st4 = SimulationService.StepToward((0, 0, 5, 0x44), 8, -20, 0x20, 0x60); // +0.8dB ≤ FIR 剩余可达(+0.9) → Phase A 纯 FIR
                Assert(st4.r == 5 && st4.f > 0x44 && st4.f <= 0x60, "Phase A：残差窗口内只动 FIR 上调（窗口内增益等效多码）");
                var st5 = SimulationService.StepToward((0, 0, 5, 0x44), -12, -20, 0x20, 0x60); // -1.2dB ≤ 剩余(-1.3) → Phase A 纯 FIR 下调
                Assert(st5.r == 5 && st5.f < 0x44 && st5.f >= 0x20, "Phase A 负向：只动 FIR 下调（窗口内增益等效多码）");
                var st6 = SimulationService.StepToward((0, 0, 5, 0x60), 20, -20, 0x20, 0x60); // FIR 已在上限 → Phase B：回中 0x44(补偿-0.9dB)+RES 升 1 档+FIR 回上限精调
                Assert(st6.r == 4 && st6.f >= 0x5E, "Phase B 回中：FIR 0x60→0x44 补偿残差，RES 换档后 FIR 精调回上限（0x5F/0x60 增益等效）");
                var st7 = SimulationService.StepToward((0, 0, 8, 0x44), 50, +20, 0x20, 0x60); // 设备方向相反（实测斜率 +2dB/档）：RES 升 2 档
                Assert(st7.r == 10, "实测斜率自适应：RES 方向按实测斜率翻转");

                result.Add("ReaderProtocol 自检通过 ✓");
            }
            catch (Exception ex)
            {
                result.Add("ReaderProtocol 自检失败: " + ex.Message);
            }
            return result;
        }

        private static void Assert(bool cond, string name)
        {
            if (!cond) throw new InvalidOperationException("断言失败: " + name);
        }
    }
}
