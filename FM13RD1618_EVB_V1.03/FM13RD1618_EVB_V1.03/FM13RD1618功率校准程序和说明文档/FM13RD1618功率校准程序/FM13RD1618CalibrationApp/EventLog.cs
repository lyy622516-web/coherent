using Newtonsoft.Json;
using System;
using System.Collections.Generic;
using System.IO;
using System.Text;

namespace FM13RD1618CalibrationApp
{
    /// <summary>
    /// 日志：内存环形缓冲 + app.log 文件双写；前端按 id 增量拉取
    /// </summary>
    public class EventLog
    {
        public class Entry
        {
            [JsonProperty("id")] public long Id { get; set; }
            [JsonProperty("time")] public string Time { get; set; }
            [JsonProperty("channel")] public string Channel { get; set; }   // reader | meter | system
            [JsonProperty("dir")] public string Dir { get; set; }       // tx | rx | -
            [JsonProperty("hex")] public string Hex { get; set; }
            [JsonProperty("desc")] public string Desc { get; set; }
        }

        private readonly List<Entry> _entries = new List<Entry>();
        private readonly object _lock = new object();
        private long _nextId = 1;
        private readonly string _file;

        public EventLog()
        {
            try
            {
                var dir = AppDomain.CurrentDomain.BaseDirectory;
                _file = Path.Combine(dir, "app.log");
                if (File.Exists(_file) && new FileInfo(_file).Length > 2 * 1024 * 1024) File.Delete(_file);
            }
            catch { _file = null; }
        }

        public long NextId => _nextId;

        public void Push(string channel, string dir, string hex, string desc)
        {
            Entry e;
            lock (_lock)
            {
                // id 分配必须在锁内：并发 Push 在锁外自增会产生重复 id，前端按 id 增量拉取时丢日志
                e = new Entry
                {
                    Id = _nextId++,
                    Time = DateTime.Now.ToString("HH:mm:ss.fff"),
                    Channel = channel,
                    Dir = dir,
                    Hex = hex ?? "",
                    Desc = desc ?? ""
                };
                _entries.Add(e);
                if (_entries.Count > 4000) _entries.RemoveRange(0, _entries.Count - 4000);
            }
            if (_file != null)
            {
                try
                {
                    File.AppendAllText(_file,
                        string.Format("[{0}] {1} {2} {3} {4}\r\n", e.Time, channel, dir, hex, desc), Encoding.UTF8);
                }
                catch { }
            }
        }

        public List<Entry> Query(string channel, string dir, string q, int limit = 400)
        {
            lock (_lock)
            {
                var list = new List<Entry>();
                for (int i = _entries.Count - 1; i >= 0 && list.Count < limit; i--)
                {
                    var e = _entries[i];
                    if (channel != "all" && e.Channel != channel) continue;
                    if (dir != "all" && e.Dir != dir) continue;
                    if (!string.IsNullOrEmpty(q) &&
                        e.Hex.IndexOf(q, StringComparison.OrdinalIgnoreCase) < 0 &&
                        e.Desc.IndexOf(q, StringComparison.OrdinalIgnoreCase) < 0) continue;
                    list.Add(e);
                }
                return list;
            }
        }

        public int Count { get { lock (_lock) return _entries.Count; } }

        public void Clear()
        {
            lock (_lock) _entries.Clear();
        }
    }
}
