using System;
using System.Drawing;
using System.Windows.Forms;
using Microsoft.Web.WebView2.Core;
using Microsoft.Web.WebView2.WinForms;

namespace FM13RD1618CalibrationApp
{
    /// <summary>
    /// 主窗体：原生窗口 + 内嵌 WebView2，加载本地 HTTP 服务页面
    /// </summary>
    public class MainForm : Form
    {
        private readonly EventLog _log = new EventLog();
        private readonly AppSettings _settings = new AppSettings();
        private readonly IInstrument _meter;
        private readonly ReaderSerialDriver _reader;
        private readonly SweepService _sweep;
        private SimulationService _sim;
        private HttpServer _http;
        private WebView2 _webView;

        public MainForm(bool headless = false)
        {
            Text = "FM13RD1618 功率校准台" + (headless ? "（无界面模式）" : "");
            // 窗体图标：取 exe 内嵌图标（csproj ApplicationIcon = app.ico，由 make_icon.ps1 生成）
            try { Icon = System.Drawing.Icon.ExtractAssociatedIcon(System.Reflection.Assembly.GetExecutingAssembly().Location); } catch { }
            StartPosition = FormStartPosition.CenterScreen;
            Size = new Size(1440, 900);
            MinimumSize = new Size(1150, 740);
            Font = new Font("Microsoft YaHei UI", 9F);
            BackColor = Color.FromArgb(11, 15, 20);

            var args = Environment.GetCommandLineArgs();
            bool simMeter = Array.IndexOf(args, "--sim-meter") >= 0;
            // 诊断：记录 ini 查找路径与结果，便于定位"找不到 ini"类问题
            _log.Push("system", "-", "-", "配置目录 " + AppDomain.CurrentDomain.BaseDirectory + "，ini=" + _settings.IniPath + "，存在=" + (_settings.IniExists ? "是" : "否"));
            // 配置告警：布尔值拼写错误（如 CalibAgain=ture）等会静默按默认值生效，启动时显式提醒
            try
            {
                _settings.LoadConfig();
                foreach (var w in _settings.LatestConfigWarnings)
                    _log.Push("system", "-", "-", "⚠ 配置告警：" + w);
            }
            catch { }
            // 未找到 ini：按程序默认值自动创建（内嵌模板注释 + 代码默认键值），不再弹窗询问。
            // 创建失败（目录不可写等）时本次用默认参数运行，界面「配置」页会显示真实 ini 状态
            if (!_settings.IniExists)
            {
                bool created = _settings.EnsureDefaultIni();
                _log.Push("system", "-", "-", created
                    ? "未找到 ini，已按程序默认值自动创建 " + _settings.IniPath
                    : "未找到 ini 且自动创建失败（目录不可写？），本次使用默认参数（查找路径 " + _settings.IniPath + "）");
            }
            // 功率计类型唯一依据：ini [Meter] Type（N1911A/N9000A/N9030B/XSA 系列/Sim，均为 USB/VISA 连接）；
            // 仅启动时读取，修改类型后需重启程序生效
            var meterType = simMeter ? "Sim" : _settings.Get("Meter", "Type", "N1911A");
            _meter = InstrumentManager.Create(meterType, _log);
            AutoConnectMeter(meterType);

            // 读写器：尝试打开配置的串口，失败则回退模拟
            var readerCom = _settings.Get("Reader", "ComPort", "");
            int readerBaud = int.TryParse(_settings.Get("Reader", "BaudRate", "115200"), out var rb) ? rb : 115200;
            _reader = new ReaderSerialDriver(_log);
            if (!string.IsNullOrWhiteSpace(readerCom))
            {
                try { _reader.Open(readerCom, readerBaud); }
                catch (Exception ex) { _log.Push("system", "-", "-", "读写器串口打开失败（" + readerCom + "）: " + ex.Message); }
            }

            _sim = new SimulationService(_log, _settings, _meter, _reader);
            _sweep = new SweepService(_sim, _log, _settings);   // 功率遍历（启动自动加载参考表 CSV）
            _sim.AttachSweepTable(() => _sweep.CurrentTable);   // 表驱动校准：注入参考表提供者（表重载后取新实例）
            _http = new HttpServer(_sim, _log, _settings, _meter, _sweep);
            if (!_http.Start())
            {
                MessageBox.Show(this, "本地 HTTP 服务启动失败，请以管理员身份运行或检查端口占用。",
                    "启动失败", MessageBoxButtons.OK, MessageBoxIcon.Error);
                Close();
                return;
            }
            Text = "FM13RD1618 功率校准台 — " + _http.BaseUrl;
            if (!headless) InitWebView();
        }

        /// <summary>按 [Meter] Type 创建的仪器自动连接（仪器均为 USB/VISA）：
        /// 优先用 VisaAddress，失败或留空则按型号 IDN 发现</summary>
        private void AutoConnectMeter(string type)
        {
            try
            {
                if (type == "Sim" || type == "模拟器")
                {
                    _meter.Connect("SIM::N1911A::0");
                    return;
                }
                var addr = _settings.Get("Meter", "VisaAddress", "");
                if (string.IsNullOrWhiteSpace(addr))
                {
                    var list = _meter is AgN191xInstrument ag ? ag.DiscoverPowerMeters()
                             : _meter is N9030BInstrument sa ? sa.DiscoverSpectrumAnalyzers()
                             : _meter.Discover();   // OWON 等：Discover 已按 IDN 过滤
                    if (list.Count > 0) addr = list[0];
                }
                if (!string.IsNullOrWhiteSpace(addr))
                {
                    if (!_meter.Connect(addr))
                    {
                        _log.Push("meter", "-", "-", "配置地址连接失败（" + addr + "），尝试自动发现…");
                        var list2 = _meter is AgN191xInstrument ag2 ? ag2.DiscoverPowerMeters()
                                  : _meter is N9030BInstrument sa2 ? sa2.DiscoverSpectrumAnalyzers()
                                  : _meter.Discover();
                        foreach (var a in list2)
                        {
                            if (_meter.Connect(a)) { _log.Push("meter", "-", "-", "已自动连接功率计 " + a); break; }
                        }
                    }
                }
                else
                    _log.Push("meter", "-", "-", "未配置功率计地址，可在「配置」中设置或发现");
            }
            catch { }
        }

        private async void InitWebView()
        {
            _webView = new WebView2 { Dock = DockStyle.Fill };
            Controls.Add(_webView);

            try
            {
                var env = await CoreWebView2Environment.CreateAsync(null, AppSettings.WebView2DataDir);
                await _webView.EnsureCoreWebView2Async(env);

                _webView.CoreWebView2.Settings.AreBrowserAcceleratorKeysEnabled = true;
                _webView.CoreWebView2.Settings.AreDefaultContextMenusEnabled = true;
                _webView.CoreWebView2.Settings.IsStatusBarEnabled = false;
                _webView.CoreWebView2.Settings.AreDevToolsEnabled = true;

                Text = "FM13RD1618 功率校准台 — " + _http.BaseUrl;
                _webView.CoreWebView2.Navigate(_http.BaseUrl + "web/index.html");
            }
            catch (Exception ex)
            {
                MessageBox.Show(this,
                    "WebView2 初始化失败，请确认已安装 Microsoft Edge WebView2 Runtime（Win7 需 SP1）。\n\n" + ex.Message,
                    "初始化失败", MessageBoxButtons.OK, MessageBoxIcon.Error);
                Close();
            }
        }

        protected override void OnFormClosing(FormClosingEventArgs e)
        {
            // 退出清理：先取消后台流程（校准/验证/扫描，释放 CTS 与门控），再停 HTTP 与遍历，
            // 最后断开仪器/串口（VISA 会话不主动断开会留驻驱动进程）
            try { _sim?.Dispose(); } catch { }
            try { _http?.Stop(); } catch { }
            try { _sweep?.Dispose(); } catch { }
            try { _meter?.Disconnect(); } catch { }
            try { _reader?.Dispose(); } catch { }
            base.OnFormClosing(e);
        }
    }
}
