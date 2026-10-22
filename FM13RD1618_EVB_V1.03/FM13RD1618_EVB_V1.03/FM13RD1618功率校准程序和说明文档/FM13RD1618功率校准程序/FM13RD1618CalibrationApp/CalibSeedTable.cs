using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Text;

namespace FM13RD1618CalibrationApp
{
    /// <summary>
    /// 校准种子表（跨模块/跨次运行）：记录上一块板（或上一次校准）每个功率目标最终达标的
    /// 寄存器组合，作为下一次校准的**首选起点**（仍会实测确认，不达标照常插值/换档）。
    /// 目的：同批次批量生产时，每点通常 1 次测量即达标，显著提速。
    /// 文件格式（; 开头为说明行）：
    ///   FreqMHz,TargetDbm,SCDAC,LPF,RES,FIR,PowerDbm
    ///   915.25,15.0,3,3,5,0x44,15.12
    /// </summary>
    public class CalibSeedTable
    {
        public struct Row
        {
            public double Freq; public double Target;
            public int S, L, R, F;
            public double Power;      // 该组合上次实测功率（dBm，含线损）
        }

        private readonly Dictionary<string, Row> _map = new Dictionary<string, Row>();

        public string Path { get; private set; }
        public int Count => _map.Count;

        private static string Key(double freq, double target) =>
            freq.ToString("0.###", CultureInfo.InvariantCulture) + "|" + target.ToString("0.##", CultureInfo.InvariantCulture);

        public static CalibSeedTable Load(string path)
        {
            var t = new CalibSeedTable { Path = path };
            try
            {
                if (!File.Exists(path)) return t;
                foreach (var raw in File.ReadAllLines(path))
                {
                    var line = raw.Trim();
                    if (line.Length == 0 || line.StartsWith(";") || line.StartsWith("#")) continue;
                    if (line.StartsWith("FreqMHz", StringComparison.OrdinalIgnoreCase)) continue;   // 列名行
                    var tk = line.Split(',');
                    if (tk.Length < 6) continue;
                    if (!double.TryParse(tk[0].Trim(), NumberStyles.Float, CultureInfo.InvariantCulture, out double f)) continue;
                    if (!double.TryParse(tk[1].Trim(), NumberStyles.Float, CultureInfo.InvariantCulture, out double tgt)) continue;
                    if (!int.TryParse(tk[2].Trim(), out int s)) continue;
                    if (!int.TryParse(tk[3].Trim(), out int l)) continue;
                    if (!int.TryParse(tk[4].Trim(), out int r)) continue;
                    string fs = tk[5].Trim();
                    if (fs.StartsWith("0x", StringComparison.OrdinalIgnoreCase)) fs = fs.Substring(2);
                    if (!int.TryParse(fs, NumberStyles.HexNumber, CultureInfo.InvariantCulture, out int fir)) continue;
                    double p = 0;
                    if (tk.Length >= 7) double.TryParse(tk[6].Trim(), NumberStyles.Float, CultureInfo.InvariantCulture, out p);
                    if (s < 0 || s > 3 || l < 0 || l > 3 || r < 0 || r > 15 || fir < 0 || fir > 0x7F) continue;
                    t._map[Key(f, tgt)] = new Row { Freq = f, Target = tgt, S = s, L = l, R = r, F = fir, Power = p };
                }
            }
            catch { }
            return t;
        }

        /// <summary>查询某频率/目标功率的种子组合</summary>
        public Row? Get(double freq, double target)
        {
            string k = Key(freq, target);
            return _map.TryGetValue(k, out var v) ? v : (Row?)null;
        }

        public void Set(double freq, double target, int s, int l, int r, int f, double power)
        {
            _map[Key(freq, target)] = new Row { Freq = freq, Target = target, S = s, L = l, R = r, F = f, Power = power };
        }

        /// <summary>落盘（按频率+目标排序，带说明头）。失败静默（不影响校准流程）。</summary>
        public void Save()
        {
            try
            {
                var dir = System.IO.Path.GetDirectoryName(Path);
                if (!string.IsNullOrEmpty(dir)) Directory.CreateDirectory(dir);
                var sb = new StringBuilder();
                sb.AppendLine("; FM13RD1618 校准种子表 v1（上一块板/上一次校准每目标达标的寄存器组合，作为下次校准首选起点）");
                sb.AppendLine("; 列: FreqMHz,TargetDbm,SCDAC(0~3),LPF(0~3),RES(0~15),FIR(0x00~0x7F 十六进制),PowerDbm(上次实测,含线损)");
                sb.AppendLine("; 用法: 程序启动自动加载并作为每点起测组合（仍会实测确认，不达标照常查表/插值/换档）；");
                sb.AppendLine(";       同批次批量生产时通常每点 1 次测量即达标；换产品/换批次时删除本文件即可（不影响正确性）");
                sb.AppendLine("; 更新: " + DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss"));
                sb.Append("FreqMHz,TargetDbm,SCDAC,LPF,RES,FIR,PowerDbm");
                foreach (var r in _map.Values.OrderBy(x => x.Freq).ThenBy(x => x.Target))
                {
                    sb.AppendLine();
                    sb.Append(r.Freq.ToString("0.###", CultureInfo.InvariantCulture)).Append(',')
                      .Append(r.Target.ToString("0.##", CultureInfo.InvariantCulture)).Append(',')
                      .Append(r.S).Append(',').Append(r.L).Append(',').Append(r.R).Append(',')
                      .Append("0x").Append(r.F.ToString("X2")).Append(',')
                      .Append(r.Power.ToString("0.##", CultureInfo.InvariantCulture));
                }
                sb.AppendLine();
                File.WriteAllText(Path, sb.ToString(), Encoding.UTF8);
            }
            catch { }
        }
    }
}
