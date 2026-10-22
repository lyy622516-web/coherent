using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;

namespace FM13RD1618CalibrationApp
{
    /// <summary>
    /// 功率遍历参考表数据模型（从 CSV 加载，供表驱动校准查询）。
    /// · 行 = 一次实测：(SCDAC,LPF,RES) 模拟组合 + FIR(0x0D44) 码 → 实测功率 dBm（含线损补偿）@ 频率 MHz
    /// · CSV 格式：; 开头说明行忽略；数据行 SCDAC,LPF,RES,FIR(0x__十六进制),PowerDbm,FreqMHz
    /// · 查询语义（表驱动校准）：
    ///   – 选档（T0）：FIR 限孔径 [center−K, center+K] 内，锚定修正后预测功率最接近目标；
    ///     多条落进误差带时取 FIR 最靠近中心者（相位噪声最优）
    ///   – 斜率（T2）：同一 (S,L,R) 组内相邻两个 FIR 行的实测功率差 / 码差（dB/码），
    ///     用于夹逼插值（不用名义数字模型，规避 PA 压缩）
    ///   – 锚定选行：孔径内原始表功率最接近指定功率（PwrMin/PwrMax）的行
    /// </summary>
    public class SweepTable
    {
        public struct Row
        {
            public int S;       // SCDAC 档 0~3 (0x0C44 bit[9:8])
            public int L;       // LPF 档 0~3 (0x0C45 bit[5:4])
            public int R;       // RES 档 0~15 (0x0C46 bit[7:4])
            public int F;       // FIR 码 0x00~0x7F (0x0D44 bit[6:0])
            public double Power;// 实测功率 dBm（含线损补偿）
            public double Freq; // 遍历频率 MHz
        }

        public List<Row> Rows { get; } = new List<Row>();
        public string SourcePath = "";
        public DateTime FileTime;
        public int BadLines;

        /// <summary>按 (S,L,R) 分组、组内按 FIR 码升序（斜率查询用）</summary>
        private Dictionary<(int s, int l, int r), List<Row>> _byCombo;

        public int Count => Rows.Count;

        public void Build()
        {
            _byCombo = Rows.GroupBy(r => (r.S, r.L, r.R))
                .ToDictionary(g => g.Key, g => g.OrderBy(x => x.F).ToList());
        }

        /* ---------------- 加载 ---------------- */

        public static SweepTable Load(string path)
        {
            var t = new SweepTable { SourcePath = path };
            if (!File.Exists(path)) { t.Build(); return t; }
            try { t.FileTime = File.GetLastWriteTime(path); } catch { }
            foreach (var raw in File.ReadAllLines(path))
            {
                var row = ParseLine(raw);
                if (row.HasValue) t.Rows.Add(row.Value);
            }
            t.Build();
            return t;
        }

        /// <summary>解析一行数据（; / # 开头为说明行；列名行跳过）；FIR 兼容 0x 十六进制与十进制</summary>
        public static Row? ParseLine(string raw)
        {
            if (string.IsNullOrWhiteSpace(raw)) return null;
            var line = raw.Trim();
            if (line.StartsWith(";") || line.StartsWith("#")) return null;
            if (line.StartsWith("SCDAC,", StringComparison.OrdinalIgnoreCase)) return null;   // 列名行
            var tk = line.Split(',');
            if (tk.Length < 5) return null;
            if (!int.TryParse(tk[0].Trim(), out int s)) return null;
            if (!int.TryParse(tk[1].Trim(), out int l)) return null;
            if (!int.TryParse(tk[2].Trim(), out int r)) return null;
            if (!TryParseHex(tk[3].Trim(), out int f)) return null;
            if (!double.TryParse(tk[4].Trim(), NumberStyles.Float, CultureInfo.InvariantCulture, out double p)) return null;
            double freq = 915.25;
            if (tk.Length >= 6 && !double.TryParse(tk[5].Trim(), NumberStyles.Float, CultureInfo.InvariantCulture, out freq)) freq = 915.25;
            if (s < 0 || s > 3 || l < 0 || l > 3 || r < 0 || r > 15 || f < 0 || f > 0x7F) return null;
            return new Row { S = s, L = l, R = r, F = f, Power = p, Freq = freq };
        }

        private static bool TryParseHex(string s, out int v)
        {
            s = s.Trim();
            if (s.StartsWith("0x", StringComparison.OrdinalIgnoreCase)) s = s.Substring(2);
            return int.TryParse(s, NumberStyles.HexNumber, CultureInfo.InvariantCulture, out v);
        }

        /* ---------------- 频率行选择 ---------------- */

        /// <summary>当前频率的行（±0.01MHz）；不足 minCount 时退回全部行并置 freqFallback。
        /// 表只扫了主频点、而校准在其他频点进行时，靠锚定 Δ 修正 + 此回退继续工作。</summary>
        public List<Row> FreqRows(double freqMhz, int minCount = 8)
        {
            var hit = Rows.Where(r => Math.Abs(r.Freq - freqMhz) <= 0.01).ToList();
            if (hit.Count >= minCount) return hit;
            return Rows;
        }

        public bool HasFreq(double freqMhz) => Rows.Any(r => Math.Abs(r.Freq - freqMhz) <= 0.01);

        /* ---------------- 查询：选档（T0） ---------------- */

        /// <summary>孔径内选档：修正预测功率 pred = P + (a + b·P)。
        /// ①存在 pred 落进 [target+errMin, target+errMax] 的行 → 其中 FIR 最接近 center 者（带内优先+相位噪声最优）；
        /// ②否则取 |pred−target| 最小者。无孔径内行返回 null。</summary>
        public Row? SelectAperture(double freqMhz, double target, double a, double b,
            int center, int radius, double errMin, double errMax, out double predPower,
            HashSet<(int s, int l, int r)> excludeGears = null)
        {
            predPower = 0;
            Row? best = null;
            double bestKey = double.MaxValue;
            bool bandFound = false;
            foreach (var r in FreqRows(freqMhz))
            {
                if (r.F < center - radius || r.F > center + radius) continue;
                if (excludeGears != null && excludeGears.Contains((r.S, r.L, r.R))) continue;   // 已试过的模拟档
                double pred = r.Power + (a + b * r.Power);
                double err = pred - target;
                bool inBand = err >= errMin && err <= errMax;
                // 排序键：带内(0)优先于带外(1)；带内比 |F−center|（贴中心），带外比 |err|
                double key = (inBand ? 0 : 1) * 1e9 + (inBand ? Math.Abs(r.F - center) : Math.Abs(err));
                if (!bandFound && inBand) { bandFound = true; bestKey = double.MaxValue; }   // 首个带内行重置比较
                if (key < bestKey) { bestKey = key; best = r; predPower = pred; }
            }
            return best;
        }

        /// <summary>锚定选行：孔径内原始表功率最接近 power 的行（锚定发生在 Δ 已知之前，用原始值）</summary>
        public Row? NearestApertureRaw(double freqMhz, double power, int center, int radius)
        {
            Row? best = null; double bd = double.MaxValue;
            foreach (var r in FreqRows(freqMhz))
            {
                if (r.F < center - radius || r.F > center + radius) continue;
                double d = Math.Abs(r.Power - power);
                if (d < bd) { bd = d; best = r; }
            }
            return best;
        }

        /// <summary>按组合查表原始功率：同 (S,L,R) 组内 FIR 码最近行（|Δ码| ≤ maxFirDist）。
        /// 用于实时补偿的残差计算（实测 − 表预测）：插值产生的奇数码也能对上扫描步进为 2 的表行。
        /// 表含本频行时只取本频；无满足距离的行返回 null。</summary>
        public double? ComboPower(double freqMhz, int s, int l, int r, int f, int maxFirDist = 2)
        {
            if (_byCombo == null) Build();
            if (!_byCombo.TryGetValue((s, l, r), out var list) || list.Count == 0) return null;
            bool hasFreq = Rows.Any(x => Math.Abs(x.Freq - freqMhz) <= 0.01);
            Row? best = null; int bd = int.MaxValue;
            foreach (var row in list)
            {
                if (hasFreq && Math.Abs(row.Freq - freqMhz) > 0.01) continue;
                int d = Math.Abs(row.F - f);
                if (d <= maxFirDist && d < bd) { bd = d; best = row; }
            }
            return best?.Power;
        }

        /* ---------------- 查询：局部斜率（T2 插值） ---------------- */

        /// <summary>同一 (S,L,R) 组内、紧邻指定码 f 的相邻两 FIR 行的实测斜率（dB/码）。
        /// 优先取覆盖 f 的区间，其次端点最近的区间；表含本频行时只算本频。
        /// 用实测斜率而非名义数字增益模型：PA 压缩区数字增益会"打折扣"。组内不足 2 行返回 NaN。</summary>
        public double FirSlopeNear(double freqMhz, int s, int l, int r, int f)
        {
            if (_byCombo == null) Build();
            if (!_byCombo.TryGetValue((s, l, r), out var list) || list.Count < 2) return double.NaN;
            double best = double.NaN; double bd = double.MaxValue;
            for (int i = 0; i + 1 < list.Count; i++)
            {
                bool freqOk = Math.Abs(list[i].Freq - freqMhz) <= 0.01 || !Rows.Any(x => Math.Abs(x.Freq - freqMhz) <= 0.01);
                if (!freqOk) continue;
                int df = list[i + 1].F - list[i].F;
                if (df <= 0) continue;
                double slope = (list[i + 1].Power - list[i].Power) / df;
                // 与查询码的距离：对覆盖 f 取 0，否则取区间端点距离
                double d = (f >= list[i].F && f <= list[i + 1].F) ? 0
                    : Math.Min(Math.Abs(f - list[i].F), Math.Abs(f - list[i + 1].F));
                if (d < bd) { bd = d; best = slope; }
            }
            return best;
        }

        /* ---------------- 兼容查询（回退/外部使用） ---------------- */

        /// <summary>目标功率 → 最近行（不限孔径；校准预留接口/诊断用）</summary>
        public Row? FindNearest(double targetDbm, double freqMhz = 0)
        {
            Row? best = null; double bd = double.MaxValue;
            foreach (var r in Rows)
            {
                if (freqMhz > 0 && Math.Abs(r.Freq - freqMhz) > 0.001) continue;
                double d = Math.Abs(r.Power - targetDbm);
                if (d < bd) { bd = d; best = r; }
            }
            return best;
        }

        /// <summary>孔径统计（/api/table/info 诊断）：孔径内行数、FIR 覆盖区间</summary>
        public (int rows, int firMin, int firMax) ApertureStats(int center, int radius)
        {
            int n = 0, lo = int.MaxValue, hi = int.MinValue;
            foreach (var r in Rows)
            {
                if (r.F < center - radius || r.F > center + radius) continue;
                n++; if (r.F < lo) lo = r.F; if (r.F > hi) hi = r.F;
            }
            return n > 0 ? (n, lo, hi) : (0, 0, 0);
        }
    }
}
