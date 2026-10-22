using Newtonsoft.Json;
using Newtonsoft.Json.Linq;
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Net;
using System.Net.Sockets;
using System.Text;
using System.Threading;

namespace FM13RD1618CalibrationApp
{
    /// <summary>
    /// 本地 HTTP 服务：HttpListener 优先，URL ACL 拒绝时回退 MiniHttpServer（TcpListener 手写 HTTP/1.1）
    /// 统一 JSON 契约 {ok:true,data:...} / {ok:false,error,code}
    /// </summary>
    public class HttpServer
    {
        private readonly SimulationService _sim;
        private readonly EventLog _log;
        private readonly AppSettings _settings;
        private readonly IInstrument _meter;
        private readonly SweepService _sweep;
        /// <summary>手动调试：开场（HOST 0xF000=0x0A）到测量发射功率的固定延时，不随 ini 配置变化</summary>
        private const int ManualMeasureDelayMs = 150;
        private HttpListener _listener;
        private MiniHttpServer _mini;
        private Thread _miniThread;
        public string BaseUrl { get; private set; }
        public int Port { get; private set; }
        private readonly string _webRoot;

        public HttpServer(SimulationService sim, EventLog log, AppSettings settings, IInstrument meter, SweepService sweep = null)
        {
            _sim = sim;
            _log = log;
            _settings = settings;
            _meter = meter;
            _sweep = sweep;
            _webRoot = WebAssets.EnsureWebRoot();
        }

        public bool Start()
        {
            var rnd = new Random();
            for (int attempt = 0; attempt < 20; attempt++)
            {
                int port = AppSettings.PickRandomPort();
                Port = port;
                BaseUrl = "http://127.0.0.1:" + port + "/";
                if (TryStartHttpListener(port)) break;
                if (TryStartMini(port)) break;
            }
            if (_listener == null && _mini == null) return false;
            try { File.WriteAllText(Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "port.txt"), Port.ToString()); } catch { }
            return true;
        }

        private bool TryStartHttpListener(int port)
        {
            try
            {
                _listener = new HttpListener();
                _listener.Prefixes.Add("http://127.0.0.1:" + port + "/");
                _listener.Start();
                var th = new Thread(ListenLoop) { IsBackground = true };
                th.Start();
                return true;
            }
            catch (HttpListenerException) { _listener = null; return false; }
            catch { _listener = null; return false; }
        }

        private bool TryStartMini(int port)
        {
            try
            {
                _mini = new MiniHttpServer(port, this);
                _miniThread = new Thread(_mini.Run) { IsBackground = true };
                _miniThread.Start();
                return true;
            }
            catch { _mini = null; return false; }
        }

        private void ListenLoop()
        {
            while (_listener != null && _listener.IsListening)
            {
                try
                {
                    var ctx = _listener.GetContext();
                    ThreadPool.QueueUserWorkItem(_ => Handle(ctx));
                }
                catch
                {
                    // 瞬时异常（如连接重置）重试而非退出：监听线程静默死亡会导致界面全部请求失败且无日志
                    bool listening = false;
                    try { listening = _listener != null && _listener.IsListening; } catch { }
                    if (listening) { Thread.Sleep(50); continue; }
                    break;
                }
            }
        }

        private void Handle(HttpListenerContext ctx)
        {
            try
            {
                var path = ctx.Request.Url.AbsolutePath;
                var query = ctx.Request.QueryString;

                if (path.StartsWith("/api/", StringComparison.OrdinalIgnoreCase))
                {
                    var req = new JObject
                    {
                        ["method"] = ctx.Request.HttpMethod.ToUpperInvariant(),
                        ["path"] = path,
                        ["query"] = QueryToJson(query)
                    };
                    if (ctx.Request.HttpMethod == "POST" && ctx.Request.ContentLength64 > 0)
                    {
                        using (var reader = new StreamReader(ctx.Request.InputStream, Encoding.UTF8))
                        {
                            var body = reader.ReadToEnd();
                            try { req["body"] = JObject.Parse(string.IsNullOrWhiteSpace(body) ? "{}" : body); }
                            catch { req["body"] = new JObject(); }
                        }
                    }
                    var resp = Route(req);
                    WriteJson(ctx.Response, resp);
                }
                else if (path == "/" || path == "/web" || path == "/web/")
                {
                    ctx.Response.StatusCode = 302;
                    ctx.Response.RedirectLocation = "/web/index.html";
                    ctx.Response.Close();
                }
                else if (path == "/favicon.ico")
                {
                    // 浏览器自动请求站点图标：无图标资源，返回 204 避免控制台 404 噪音
                    ctx.Response.StatusCode = 204;
                    ctx.Response.Close();
                }
                else
                {
                    ServeStatic(ctx, path);
                }
            }
            catch { try { ctx.Response.StatusCode = 500; ctx.Response.Close(); } catch { } }
        }

        private JObject QueryToJson(System.Collections.Specialized.NameValueCollection q)
        {
            var o = new JObject();
            foreach (var k in q.AllKeys)
                if (k != null) o[k] = q[k] ?? "";
            return o;
        }

        /// <summary>从请求体提取有效实测功率（缺失/为 0/解析失败返回 null）</summary>
        private static double? ExtractMeasured(JObject body)
        {
            try
            {
                if (body == null || body["measured"] == null) return null;
                double v = (double)body["measured"];
                return v == 0 || double.IsNaN(v) || double.IsInfinity(v) ? (double?)null : v;
            }
            catch { return null; }
        }

        /// <summary>手动调试互斥守卫：校准/验证/扫描/遍历/单步任一运行时禁止手动改硬件
        /// （写寄存器/开关场/锁频/OEM 回写会与后台流程交错，污染测量口径且无告警写进报告）。
        /// 返回 null 表示允许操作，否则返回 {ok:false,error}。</summary>
        private JObject ManualBusyGuard()
        {
            if (_sim.CalibRunning) return new JObject { ["ok"] = false, ["error"] = "校准运行中，禁止手动操作（请先中止校准）" };
            if (_sim.CalibTestRunning) return new JObject { ["ok"] = false, ["error"] = "校准验证运行中，禁止手动操作（请先终止验证）" };
            if (_sim.ScanRunning) return new JObject { ["ok"] = false, ["error"] = "功率扫描运行中，禁止手动操作（请先停止扫描）" };
            if (_sim.StepActive) return new JObject { ["ok"] = false, ["error"] = "单步校准进行中，禁止手动操作（请先重置单步）" };
            if (_sweep != null && _sweep.Running) return new JObject { ["ok"] = false, ["error"] = "功率遍历运行中，禁止手动操作（请先停止遍历）" };
            return null;
        }

        /* ---------------- 路由 ---------------- */
        public JObject Route(JObject req)
        {
            string method = (string)req["method"];
            string path = (string)req["path"];
            JObject q = (JObject)req["query"];
            JObject body = (JObject)(req["body"] ?? new JObject());
            string key = method + " " + path;

            switch (key)
            {
                case "GET /api/status":
                {
                    var p = _sim.GetProgress();
                    return Ok(new JObject
                    {
                        ["readerConnected"] = _sim.ReaderConnected,
                        ["meterConnected"] = _meter.IsConnected,
                        ["readerCom"] = _settings.Get("Reader", "ComPort", "COM3"),
                        ["meterType"] = _meter.DisplayName,
                        ["meterAddr"] = _meter.IsConnected ? (_meter.Address ?? "") : _settings.Get("Meter", "VisaAddress", ""),
                        ["cwOn"] = (bool)p["cwOn"],
                        ["freq"] = p["freq"],
                        ["calibRunning"] = (bool)p["running"],
                        ["calibPaused"] = (bool)p["paused"],
                        ["deviceConnected"] = _sim.DeviceConnected,
                        ["meterEnabled"] = _sim.MeterEnabled,
                        ["lineLoss"] = double.TryParse(_settings.Get("Meter", "LineLoss", "20"), NumberStyles.Float, CultureInfo.InvariantCulture, out var ll) ? ll : 20.0
                    });
                }
                case "GET /api/registers": return Ok(_sim.GetRegisters());
                case "GET /api/config": return Ok(_sim.Config);
                case "POST /api/config":
                    _settings.SaveConfig(body);
                    var cfg2 = _sim.Config;
                    _sim.EnsureReader((string)cfg2["reader"]["com"], (int)cfg2["reader"]["baud"]);
                    return Ok(_sim.Config);
                case "POST /api/config/reset":
                {
                    // 恢复默认配置：由后端默认值生成（前端 Mock 默认缺 restore/seedTable 等字段，直接 POST 会失败）
                    var def = _settings.ResetToDefaults();
                    _sim.EnsureReader((string)def["reader"]["com"], (int)def["reader"]["baud"]);
                    return Ok(def);
                }
                case "GET /api/ini/status": return Ok(new JObject { ["exists"] = _settings.IniExists });
                case "POST /api/ini/import":
                {
                    // 手动导入 ini：前端把用户选中的 ini 文件内容发来，后端写入程序目录并 Reload
                    string content = (string)(body["content"] ?? "");
                    if (string.IsNullOrWhiteSpace(content))
                        return Ok(new JObject { ["ok"] = false, ["error"] = "文件内容为空" });
                    try
                    {
                        File.WriteAllText(_settings.IniPath, content, new UTF8Encoding(true));
                        _settings.Reload();
                        _log.Push("system", "-", "-", "已手动导入 ini 配置（" + _settings.IniPath + "，存在=" + (_settings.IniExists ? "是" : "否") + "）");
                        return Ok(new JObject { ["ok"] = true, ["exists"] = _settings.IniExists, ["path"] = _settings.IniPath });
                    }
                    catch (Exception ex)
                    {
                        _log.Push("system", "-", "-", "导入 ini 失败: " + ex.Message);
                        return Ok(new JObject { ["ok"] = false, ["error"] = ex.Message });
                    }
                }
                case "GET /api/calibration/points": return Ok(CalibrationPoints());
                case "POST /api/calibration/start":
                {
                    var nc = RequireConnected(); if (nc != null) return nc;
                    if (_sweep != null && _sweep.Running)
                        return new JObject { ["ok"] = false, ["error"] = "功率遍历运行中，请先停止遍历再开始校准" };
                    if (_sim.CalibTestRunning)
                        return new JObject { ["ok"] = false, ["error"] = "校准验证运行中，请先终止验证再开始校准" };
                    if (!_sim.MeterEnabled)
                        return new JObject { ["ok"] = false, ["error"] = "功率计未启用（配置 [Meter] Enable=false）：校准需要测量输出功率，请在配置中启用功率计" };
                    _sim.StartCalibration(); return Ok(new JObject { ["running"] = true });
                }
                case "POST /api/calibration/pause": _sim.PauseCalibration(); return Ok(null);
                case "POST /api/calibration/resume": _sim.ResumeCalibration(); return Ok(null);
                case "POST /api/calibration/abort": _sim.AbortCalibration(); return Ok(null);
                /* 单步校准：启动状态机 + 单步执行 + 重置 + 状态查询 */
                case "POST /api/calibration/step/start":
                {
                    var nc = RequireConnected(); if (nc != null) return nc;
                    if (_sweep != null && _sweep.Running)
                        return new JObject { ["ok"] = false, ["started"] = false, ["error"] = "功率遍历运行中，请先停止遍历再开始单步校准" };
                    if (_sim.CalibTestRunning)
                        return new JObject { ["ok"] = false, ["started"] = false, ["error"] = "校准验证运行中，请先终止验证再开始单步校准" };
                    if (!_sim.MeterEnabled)
                        return new JObject { ["ok"] = false, ["started"] = false, ["error"] = "功率计未启用（配置 [Meter] Enable=false）：单步校准需要测量输出功率，请在配置中启用功率计" };
                    if (_sim.StepActive) return Ok(new JObject { ["started"] = false });
                    var r = _sim.StartStepCalibration();
                    return Ok(r);
                }
                case "POST /api/calibration/step/next":
                {
                    if (!_sim.StepActive) return Ok(new JObject { ["ok"] = false, ["error"] = "单步校准未启动" });
                    return Ok(_sim.StepNext());
                }
                case "POST /api/calibration/step/reset":
                    _sim.ResetStepCalibration(); return Ok(null);
                case "GET /api/calibration/step/status": return Ok(_sim.GetStepStatus());
                /* 通信测试：无需先连接——测试本身会尝试打开串口/连接设备，成功即建立连接标志 */
                case "POST /api/test/reader":
                {
                    var tr = _sim.TestReader();
                    if ((bool)tr["ok"]) _sim.SetDeviceConnected(true);
                    return Ok(tr);
                }
                case "POST /api/test/meter":
                {
                    var tm = _sim.TestMeter();
                    if ((bool)tm["ok"]) _sim.SetDeviceConnected(true);
                    return Ok(tm);
                }
                /* 连接设备：按当前配置重连读写器 + 功率计（功率计未启用时跳过搜索/连接，不影响读写器） */
                case "POST /api/connect":
                {
                    var cfg3 = _sim.Config;
                    bool readerOk = _sim.EnsureReader((string)cfg3["reader"]["com"], (int)cfg3["reader"]["baud"]);
                    bool meterEnabled = _sim.MeterEnabled;
                    bool meterOk = false;
                    string meterDetail = "未启用（配置 [Meter] Enable=false）";
                    if (meterEnabled)
                    {
                        meterOk = _meter.IsConnected;
                        meterDetail = meterOk ? _meter.Address : "未连接";
                        if (!meterOk)
                        {
                            try
                            {
                                if (_meter is AgN191xInstrument ag)
                                {
                                    foreach (var a in ag.DiscoverPowerMeters())
                                        if (ag.Connect(a)) { meterOk = true; meterDetail = a; break; }
                                }
                                else if (_meter is N9030BInstrument sa)
                                {
                                    foreach (var a in sa.DiscoverSpectrumAnalyzers())
                                        if (sa.Connect(a)) { meterOk = true; meterDetail = a; break; }
                                }
                                else
                                {
                                    var list = _meter.Discover();   // OWON 等：Discover 已按 IDN 过滤
                                    if (list.Count > 0 && _meter.Connect(list[0])) { meterOk = true; meterDetail = list[0]; }
                                }
                            }
                            catch (Exception ex) { _log.Push("meter", "-", "-", "自动连接失败: " + ex.Message); }
                        }
                    }
                    else
                    {
                        // 功率计未启用：视为就绪（读写器可独立操作），校准类操作由各自入口另行拦截
                        meterOk = true;
                    }
                    // 成功建立连接标志；未成功则保持未连接（前端提示先点「连接设备」）
                    if (readerOk && meterOk) _sim.SetDeviceConnected(true);
                    return Ok(new JObject
                    {
                        ["reader"] = readerOk,
                        ["readerDetail"] = readerOk ? "已连接 " + (string)cfg3["reader"]["com"] : "读写器连接失败（检查串口/波特率/占用）",
                        ["meter"] = meterOk,
                        ["meterEnabled"] = meterEnabled,
                        ["meterDetail"] = meterDetail
                    });
                }
                case "POST /api/disconnect":
                {
                    var d = _sim.Disconnect();
                    return Ok(d);
                }
                /* 功率扫描：逐档测输出功率（锁频/写寄存器/开场与校准同序列），表格+图表展示对应关系 */
                case "POST /api/scan/start":
                {
                    var nc = RequireConnected(); if (nc != null) return nc;
                    if (_sweep != null && _sweep.Running)
                        return new JObject { ["ok"] = false, ["error"] = "功率遍历运行中，请先停止遍历再开始扫描" };
                    if (!_sim.MeterEnabled)
                        return new JObject { ["ok"] = false, ["error"] = "功率计未启用（配置 [Meter] Enable=false），扫描需要测量输出功率" };
                    double fm = body != null && body["freqMhz"] != null ? (double)body["freqMhz"] : 0;
                    double pmin = body != null && body["pwrMin"] != null ? (double)body["pwrMin"] : 0;
                    double pmax = body != null && body["pwrMax"] != null ? (double)body["pwrMax"] : 0;
                    double stp = body != null && body["step"] != null ? (double)body["step"] : 1;
                    if (fm < 840 || fm > 960 || pmin >= pmax || stp <= 0 || pmax - pmin > 40)
                        return new JObject { ["ok"] = false, ["error"] = "扫描参数无效（频率 840~960MHz、下限<上限、步进>0、范围≤40dB）" };
                    bool started = _sim.StartScan(fm, pmin, pmax, stp);
                    return started ? Ok(new JObject { ["started"] = true })
                        : new JObject { ["ok"] = false, ["error"] = "已有校准/扫描进行中" };
                }
                case "POST /api/scan/stop": _sim.StopScan(); return Ok(null);
                case "GET /api/scan/status": return Ok(_sim.ScanStatus());

                /* ---------------- 功率遍历（寄存器组合穷举 → 校准参考表） ---------------- */
                case "GET /api/sweep/status": return Ok(_sweep?.Status() ?? new JObject());
                case "GET /api/sweep/points": return Ok(_sweep?.PointsJson() ?? new JArray());
                /* 校准参考表状态（文件/点数/孔径覆盖/锚定结果）：校准页显示，批次归因追溯 */
                case "GET /api/table/info": return Ok(_sim.TableAnchorInfo());
                case "POST /api/sweep/stop": _sweep?.Stop(); return Ok(null);
                case "POST /api/sweep/pause": _sweep?.Pause(); return Ok(null);
                case "POST /api/sweep/resume": _sweep?.Resume(); return Ok(null);
                case "POST /api/sweep/reload":
                {
                    if (_sweep == null) return Ok(new JObject { ["ok"] = false, ["error"] = "遍历服务未初始化" });
                    if (_sweep.Running) return Ok(new JObject { ["ok"] = false, ["error"] = "遍历运行中，请先停止再重新加载" });
                    _sweep.LoadTable();
                    return Ok(new JObject { ["ok"] = true, ["points"] = _sweep.Points });
                }
                case "POST /api/sweep/start":
                {
                    var nc = RequireConnected(); if (nc != null) return nc;
                    if (!_sim.MeterEnabled)
                        return new JObject { ["ok"] = false, ["error"] = "功率计未启用（配置 [Meter] Enable=false），遍历需要测量输出功率" };
                    var p = SweepService.SweepParams.FromIni(_settings, 915.25);
                    try
                    {
                        if (body["freqMhz"] != null) p.FreqMhz = (double)body["freqMhz"];
                        if (body["firMin"] != null) p.FirMin = (int)body["firMin"];
                        if (body["firMax"] != null) p.FirMax = (int)body["firMax"];
                        if (body["firStep"] != null) p.FirStep = Math.Max(1, (int)body["firStep"]);
                        if (body["scdacList"] != null) p.Scdac = ParseGearList((string)body["scdacList"], 0, 3, p.Scdac);
                        if (body["lpfList"] != null) p.Lpf = ParseGearList((string)body["lpfList"], 0, 3, p.Lpf);
                        if (body["resList"] != null) p.Res = ParseGearList((string)body["resList"], 0, 15, p.Res);
                        if (body["measureCnt"] != null) p.MeasureCnt = Math.Max(1, (int)body["measureCnt"]);
                        if (body["settleMs"] != null) p.SettleMs = Math.Max(0, (int)body["settleMs"]);
                        if (body["intervalMs"] != null) p.IntervalMs = (int)body["intervalMs"];
                        if (body["pwrHighEnable"] != null) p.PwrHighEnable = (bool)body["pwrHighEnable"];
                        if (body["pwrHigh"] != null) p.PwrHigh = (double)body["pwrHigh"];
                        if (body["pwrLowEnable"] != null) p.PwrLowEnable = (bool)body["pwrLowEnable"];
                        if (body["pwrLow"] != null) p.PwrLow = (double)body["pwrLow"];
                    }
                    catch (Exception ex) { return new JObject { ["ok"] = false, ["error"] = "遍历参数格式错误: " + ex.Message }; }
                    bool fresh = body["fresh"] != null && (bool)body["fresh"];
                    return Ok(_sweep.Start(p, fresh));
                }
                case "POST /api/sweep/import":
                {
                    if (_sweep == null) return Ok(new JObject { ["ok"] = false, ["error"] = "遍历服务未初始化" });
                    if (_sweep.Running) return Ok(new JObject { ["ok"] = false, ["error"] = "遍历运行中，请先停止再导入" });
                    string content = (string)(body["content"] ?? "");
                    return Ok(_sweep.ImportCsv(content));
                }
                case "GET /api/sweep/export":
                {
                    if (_sweep == null) return Ok("");
                    var csv = new JObject { ["content"] = _sweep.ExportCsv(), ["points"] = _sweep.Points };
                    return Ok(csv);
                }

                case "GET /api/calibration/progress": return Ok(_sim.GetProgress());
                case "GET /api/logs":
                    return Ok(new JObject
                    {
                        ["logs"] = JArray.FromObject(_log.Query(
                            (string)q["channel"] ?? "all",
                            (string)q["dir"] ?? "all",
                            (string)q["q"] ?? "")),
                        ["count"] = _log.Count
                    });
                case "POST /api/logs/clear": _log.Clear(); return Ok(null);
                case "POST /api/cw/on":
                {
                    var mb = ManualBusyGuard(); if (mb != null) return mb;
                    if (!_sim.SetCW(true))
                        return Ok(new JObject { ["cwOn"] = false, ["error"] = "开场指令无应答（HOST 0xF000=0x0A），请检查读写器连接" });
                    // 开场后固定延时 150ms 再测量当前实际功率（手动调试用；功率计未启用则只开场不测量）
                    {
                        if (ManualMeasureDelayMs > 0) System.Threading.Thread.Sleep(ManualMeasureDelayMs);
                        double m = 0; bool mOk = false;
                        if (_sim.MeterEnabled)
                        {
                            mOk = true;
                            try { m = _sim.MeasureOnce(); }
                            catch (Exception ex) { mOk = false; _log.Push("meter", "-", "-", "开场后测量失败: " + ex.Message); }
                        }
                        return Ok(new JObject { ["cwOn"] = true, ["measured"] = m, ["measuredOk"] = mOk });
                    }
                }
                case "POST /api/cw/off":
                {
                    var mb = ManualBusyGuard(); if (mb != null) return mb;
                    _sim.SetCW(false); return Ok(new JObject { ["cwOn"] = false });
                }
                case "POST /api/meter/measure":
                {
                    if (!_sim.MeterEnabled)
                        return new JObject { ["ok"] = false, ["error"] = "功率计未启用（配置 [Meter] Enable=false），请在配置中启用功率计" };
                    try { return Ok(new JObject { ["measured"] = _sim.MeasureOnce() }); }
                    catch (InstrumentException ex) { return new JObject { ["ok"] = false, ["error"] = ex.Message }; }
                }
                case "POST /api/registers/write":
                {
                    var mb = ManualBusyGuard(); if (mb != null) return mb;
                    var v = body["values"] ?? body;
                    var regs = _sim.WriteRegisters(
                        (uint)(long)v["scdac"], (uint)(long)v["lpf"], (uint)(long)v["res"], (uint)(long)v["fir"]);
                    // 写入成功后立即回读寄存器并显示（regs 已是 GetRegisters 的回读结果）
                    // 若当前处于开场状态，等待场建立延时后刷新一次测量功率（功率计未启用则不测量）
                    double measured = 0; bool measuredOk = false;
                    if ((bool)_sim.GetProgress()["cwOn"] && _sim.MeterEnabled)
                    {
                        if (ManualMeasureDelayMs > 0) System.Threading.Thread.Sleep(ManualMeasureDelayMs);
                        try { measured = _sim.MeasureOnce(); measuredOk = true; }
                        catch (Exception ex) { _log.Push("meter", "-", "-", "写寄存器后测量失败: " + ex.Message); }
                    }
                    return Ok(new JObject { ["registers"] = regs, ["measured"] = measured, ["measuredOk"] = measuredOk });
                }
                case "POST /api/registers/restore":
                {
                    var mb = ManualBusyGuard(); if (mb != null) return mb;
                    return Ok(_sim.RestoreRegisterBase());
                }
                /* 校准验证（[CalibTest]）：实时绘图数据源（点/轮次/进度/结论） */
                case "GET /api/calibtest/status": return Ok(_sim.CalibTestStatus());
                /* 校准验证手动控制：开始（用已有校准结果复测，不受 Enable 限制）/ 暂停 / 继续 / 终止 */
                case "POST /api/calibtest/start":
                {
                    var nc = RequireConnected(); if (nc != null) return nc;
                    if (_sweep != null && _sweep.Running)
                        return new JObject { ["ok"] = false, ["error"] = "功率遍历运行中，请先停止遍历再开始验证" };
                    if (!_sim.MeterEnabled)
                        return new JObject { ["ok"] = false, ["error"] = "功率计未启用（配置 [Meter] Enable=false）：验证需要测量输出功率，请在配置中启用功率计" };
                    return Ok(_sim.StartCalibTest());
                }
                case "POST /api/calibtest/pause": _sim.PauseCalibTest(); return Ok(null);
                case "POST /api/calibtest/resume": _sim.ResumeCalibTest(); return Ok(null);
                case "POST /api/calibtest/abort": _sim.AbortCalibTest(); return Ok(null);
                case "POST /api/registers/save-seed":
                {
                    // 手动调试"一键存为标定值"：当前寄存器值 + 锁频频率 + 当前实测功率 → ini 基准种子
                    // （功率仅随种子保存，用于校准锚点的 ±容差 发射异常判断，不参与调整算法）
                    double? meas = ExtractMeasured(body);
                    return Ok(_sim.SaveAsSeed(meas));
                }
                case "POST /api/reader/lockfreq":
                {
                    // 手动调试锁频：锁定读写器频率并同步功率计测量频率（存为标定值时记录该频率）
                    var mb = ManualBusyGuard(); if (mb != null) return mb;
                    double fm = body != null && body["freqMhz"] != null ? (double)body["freqMhz"] : 0;
                    return Ok(_sim.LockFreqManual(fm));
                }
                case "GET /api/history": return Ok(JArray.FromObject(_sim.GetHistory()));
                case "POST /api/history/clear": _sim.ClearHistory(); return Ok(null);
                case "POST /api/history/record":
                {
                    // 手动调试历史：优先用前端传来的实测功率（避免二次测量），未传则现场测一次
                    double? meas = ExtractMeasured(body);
                    return Ok(_sim.RecordHistory((string)body["op"] ?? "手动调整", meas));
                }
                case "GET /api/coms": return Ok(ComPorts());
                case "GET /api/discover/meter": return Ok(DiscoverMeters());
                case "GET /api/report":
                {
                    var rep = _sim.BuildReport();
                    return rep == null ? Ok(null) : Ok(rep);
                }
                case "GET /api/oem/caldata": return Ok(_sim.GetOemData(_sim.Config));
                case "POST /api/oem/caldata":
                {
                    var mb = ManualBusyGuard(); if (mb != null) return mb;
                    _sim.WriteOemData((JArray)body["entries"] ?? new JArray());
                    return Ok(null);
                }
                default: return Error("未知路由: " + key, 404);
            }
        }

        private JArray CalibrationPoints()
        {
            var cfg = _sim.Config;
            var arr = new JArray();
            // 功率步进固定 1 dB（整数 dBm 档；ini 已移除 PwrStep 配置）
            foreach (var f in (cfg["freqPoints"] as JArray).Values<double>())
                for (double p = (double)cfg["pwrMax"]; p >= (double)cfg["pwrMin"] - 1e-9; p -= 1)
                    arr.Add(new JObject { ["freq"] = f, ["target"] = Math.Round(p * 100) / 100 });
            return arr;
        }

        private JArray ComPorts()
        {
            try
            {
                var arr = new JArray();
                var portNames = System.IO.Ports.SerialPort.GetPortNames().OrderBy(x => x).ToList();
                foreach (var p in portNames) arr.Add(new JObject { ["name"] = p, ["desc"] = "串口 " + p });
                if (arr.Count == 0) arr.Add(new JObject { ["name"] = "COM3", ["desc"] = "模拟串口" });
                return arr;
            }
            catch { return new JArray(new JObject { ["name"] = "COM3", ["desc"] = "模拟串口" }); }
        }

        private JArray DiscoverMeters()
        {
            // 功率计发现：VISA 枚举 + IDN 探测（N1911A 仅功率计、频谱仪仅同型号、OWON 按 IDN 过滤）
            var arr = new JArray();
            try
            {
                IEnumerable<string> addrs = _meter is AgN191xInstrument ag ? ag.DiscoverPowerMeters()
                        : _meter is N9030BInstrument sa ? sa.DiscoverSpectrumAnalyzers()
                        : _meter.Discover();
                foreach (var addr in addrs)
                    arr.Add(new JObject { ["address"] = addr, ["name"] = _meter.DisplayName + " · " + addr });
            }
            catch { }
            if (arr.Count == 0)
                arr.Add(new JObject { ["address"] = "USB0::0x0957::0x1A19::MY50001234::0::INSTR", ["name"] = "N1911A Power Meter（未发现，可手动输入）" });
            return arr;
        }

        /* ---------------- 静态文件 ---------------- */
        /// <summary>静态文件根目录（规范化），带结尾分隔符用于前缀比较：
        /// 无分隔符的 StartsWith 会放过同名兄弟目录（如 web-evil\）</summary>
        private string WebRootPrefix
        {
            get
            {
                var root = Path.GetFullPath(_webRoot);
                if (!root.EndsWith(Path.DirectorySeparatorChar.ToString())) root += Path.DirectorySeparatorChar;
                return root;
            }
        }

        private void ServeStatic(HttpListenerContext ctx, string path)
        {
            string rel = path.TrimStart('/');
            if (rel.StartsWith("web/", StringComparison.OrdinalIgnoreCase)) rel = rel.Substring(4);
            var full = Path.GetFullPath(Path.Combine(_webRoot, rel));
            if (!full.StartsWith(WebRootPrefix, StringComparison.OrdinalIgnoreCase))
            {
                ctx.Response.StatusCode = 403; ctx.Response.Close(); return;
            }
            if (!File.Exists(full)) { ctx.Response.StatusCode = 404; ctx.Response.Close(); return; }
            var ext = Path.GetExtension(full).ToLowerInvariant();
            var mime = ext == ".html" ? "text/html; charset=utf-8"
                : ext == ".css" ? "text/css; charset=utf-8"
                : ext == ".js" ? "application/javascript; charset=utf-8"
                : ext == ".json" ? "application/json"
                : ext == ".png" ? "image/png"
                : ext == ".jpg" || ext == ".jpeg" ? "image/jpeg"
                : ext == ".svg" ? "image/svg+xml"
                : "application/octet-stream";
            try
            {
                var bytes = File.ReadAllBytes(full);
                ctx.Response.ContentType = mime;
                // 禁止 WebView2 缓存 JS/CSS/HTML：本地开发时频繁改动静态文件，缓存会导致前端跑旧逻辑
                ctx.Response.Headers["Cache-Control"] = "no-store, no-cache, must-revalidate";
                ctx.Response.Headers["Pragma"] = "no-cache";
                ctx.Response.ContentLength64 = bytes.Length;
                ctx.Response.OutputStream.Write(bytes, 0, bytes.Length);
            }
            catch { ctx.Response.StatusCode = 500; }
            ctx.Response.Close();
        }

        /* ---------------- 响应契约 ---------------- */
        public static JObject Ok(JToken data) => new JObject { ["ok"] = true, ["data"] = data };

        /* 设备未连接时拒绝校准/标定，提示先测试或连接 */
        private JObject RequireConnected()
        {
            if (_sim.DeviceConnected) return null;
            return new JObject { ["ok"] = false, ["error"] = "请先通过「通信测试」或点击顶栏「连接设备」建立连接" };
        }

        /// <summary>遍历档位列表解析："2,3" → [2,3]；空串 → 默认全档</summary>
        private static List<int> ParseGearList(string s, int min, int max, List<int> def)
        {
            if (string.IsNullOrWhiteSpace(s)) return def;
            var list = new List<int>();
            foreach (var t in s.Split(',', ';'))
                if (int.TryParse(t.Trim(), out int v) && v >= min && v <= max && !list.Contains(v)) list.Add(v);
            return list.Count > 0 ? list : def;
        }
        public static JObject Error(string msg, int code) => new JObject { ["ok"] = false, ["error"] = msg, ["code"] = code };

        private void WriteJson(HttpListenerResponse resp, JObject obj)
        {
            var json = obj.ToString(Formatting.None);
            var bytes = Encoding.UTF8.GetBytes(json);
            resp.StatusCode = 200;
            resp.ContentType = "application/json; charset=utf-8";
            resp.ContentLength64 = bytes.Length;
            resp.OutputStream.Write(bytes, 0, bytes.Length);
            resp.Close();
        }

        public void Stop()
        {
            try { _listener?.Stop(); _listener?.Close(); } catch { }
            try { _mini?.Stop(); } catch { }
        }

        /* ---------------- MiniHttpServer 回退实现 ---------------- */
        private class MiniHttpServer
        {
            private readonly TcpListener _tcp;
            private volatile bool _running = true;
            private readonly HttpServer _parent;
            public MiniHttpServer(int port, HttpServer parent)
            {
                _parent = parent;
                _tcp = new TcpListener(IPAddress.Loopback, port);
                _tcp.Start();
            }

            public void Run()
            {
                while (_running)
                {
                    TcpClient client;
                    try { client = _tcp.AcceptTcpClient(); }
                    catch { break; }
                    ThreadPool.QueueUserWorkItem(_ => HandleClient(client));
                }
            }

            private void HandleClient(TcpClient client)
            {
                try
                {
                    client.ReceiveTimeout = 10000;
                    var stream = client.GetStream();
                    // 按字节读取请求头直到空行（\r\n\r\n）：不能用 StreamReader——其内部缓冲在 ReadLine 时
                    // 会把同一 TCP 段内的 body 字节一并读走，随后直接 stream.Read 拿不到请求体（POST 全部失效）
                    var headerBytes = new List<byte>();
                    bool headerEnd = false;
                    while (headerBytes.Count < 64 * 1024)
                    {
                        int b0 = stream.ReadByte();
                        if (b0 < 0) break;
                        headerBytes.Add((byte)b0);
                        int n = headerBytes.Count;
                        if (n >= 4 && headerBytes[n - 4] == 13 && headerBytes[n - 3] == 10 && headerBytes[n - 2] == 13 && headerBytes[n - 1] == 10)
                        {
                            headerEnd = true; break;
                        }
                    }
                    if (!headerEnd) { client.Close(); return; }
                    var requestLines = Encoding.UTF8.GetString(headerBytes.ToArray())
                        .Split(new[] { "\r\n" }, StringSplitOptions.RemoveEmptyEntries).ToList();
                    if (requestLines.Count == 0) { client.Close(); return; }

                    var first = requestLines[0].Split(' ');
                    string method = first.Length > 0 ? first[0] : "GET";
                    string rawPath = first.Length > 1 ? first[1] : "/";
                    // 先做 URL 解码再进入文件定位（含中文/%XX 的资源）；解码后规范化仍受 webRoot 前缀校验约束
                    string path = Uri.UnescapeDataString(rawPath.Split('?')[0]);
                    var query = new JObject();
                    if (rawPath.Contains("?"))
                    {
                        foreach (var kv in rawPath.Substring(rawPath.IndexOf('?') + 1).Split('&'))
                        {
                            var pair = kv.Split('=');
                            if (pair.Length > 1) query[Uri.UnescapeDataString(pair[0])] = Uri.UnescapeDataString(pair[1]);
                        }
                    }

                    int contentLen = 0;
                    foreach (var h in requestLines.Skip(1))
                    {
                        if (h.StartsWith("Content-Length:", StringComparison.OrdinalIgnoreCase))
                            int.TryParse(h.Substring(15).Trim(), out contentLen);
                    }
                    string bodyStr = "";
                    if (contentLen > 0)
                    {
                        if (contentLen > 10 * 1024 * 1024) { client.Close(); return; }   // 请求体上限 10MB，防超大声明耗尽内存
                        var buf = new byte[contentLen];
                        int read = 0;
                        while (read < contentLen)
                        {
                            int n = stream.Read(buf, read, contentLen - read);
                            if (n <= 0) break;   // 对端提前关闭：立即放弃，避免无超时的死循环烧线程
                            read += n;
                        }
                        bodyStr = Encoding.UTF8.GetString(buf, 0, read);
                    }

                    JObject body = new JObject();
                    if (bodyStr.Length > 0) { try { body = JObject.Parse(bodyStr); } catch { } }

                    byte[] respBytes;
                    int status = 200;
                    string contentType = "application/json; charset=utf-8";

                    if (path.StartsWith("/api/"))
                    {
                        var req = new JObject { ["method"] = method.ToUpperInvariant(), ["path"] = path, ["query"] = query, ["body"] = body };
                        respBytes = Encoding.UTF8.GetBytes(_parent.Route(req).ToString(Formatting.None));
                    }
                    else if (path == "/" || path == "/web" || path == "/web/")
                    {
                        status = 302;
                        respBytes = new byte[0];
                    }
                    else if (path == "/favicon.ico")
                    {
                        status = 204;   // 无站点图标：204 避免浏览器控制台 404
                        respBytes = new byte[0];
                    }
                    else
                    {
                        var rel = path.TrimStart('/');
                        if (rel.StartsWith("web/")) rel = rel.Substring(4);
                        var full = Path.GetFullPath(Path.Combine(_parent._webRoot, rel));
                        // 路径穿越防护（与主路径 ServeStatic 同一口径）：规范化后必须仍在 web 根目录内
                        if (!full.StartsWith(_parent.WebRootPrefix, StringComparison.OrdinalIgnoreCase))
                        {
                            status = 403; respBytes = Encoding.UTF8.GetBytes("Forbidden");
                        }
                        else if (!File.Exists(full)) { status = 404; respBytes = Encoding.UTF8.GetBytes("Not Found"); }
                        else
                        {
                            respBytes = File.ReadAllBytes(full);
                            var ext = Path.GetExtension(full).ToLowerInvariant();
                            contentType = ext == ".html" ? "text/html; charset=utf-8"
                                : ext == ".css" ? "text/css; charset=utf-8"
                                : ext == ".js" ? "application/javascript; charset=utf-8"
                                : "application/octet-stream";
                        }
                    }

                    var header = new StringBuilder();
                    header.Append("HTTP/1.1 ").Append(status).AppendLine(status == 302 ? " Found" : " OK");
                    header.Append("Content-Type: ").AppendLine(contentType);
                    header.Append("Content-Length: ").AppendLine(respBytes.Length.ToString());
                    // 禁止缓存：本地静态文件频繁改动，避免 WebView2 跑旧 JS
                    header.AppendLine("Cache-Control: no-store, no-cache, must-revalidate");
                    header.AppendLine("Pragma: no-cache");
                    if (status == 302) header.AppendLine("Location: /web/index.html");
                    header.AppendLine("Connection: close");
                    header.AppendLine();
                    var headBytes = Encoding.ASCII.GetBytes(header.ToString());
                    stream.Write(headBytes, 0, headBytes.Length);
                    stream.Write(respBytes, 0, respBytes.Length);
                    stream.Flush();
                    client.Close();
                }
                catch { try { client.Close(); } catch { } }
            }

            public void Stop() { _running = false; try { _tcp.Stop(); } catch { } }
        }
    }
}
