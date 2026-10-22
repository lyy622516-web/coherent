using System;
using System.IO;
using System.Threading;
using System.Windows.Forms;

namespace FM13RD1618CalibrationApp
{
    internal static class Program
    {
        private const string MutexName = "FM13RD1618CalibrationApp_SingleInstance";

        [STAThread]
        static void Main(string[] args)
        {
            // 全局异常兜底：任何未处理异常写入 app.log，便于现场定位
            AppDomain.CurrentDomain.UnhandledException += (s, e) =>
            {
                try { File.AppendAllText(Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "app.log"),
                    "[" + DateTime.Now.ToString("HH:mm:ss") + "] FATAL: " + e.ExceptionObject + "\r\n"); } catch { }
            };
            Application.ThreadException += (s, e) =>
            {
                try { File.AppendAllText(Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "app.log"),
                    "[" + DateTime.Now.ToString("HH:mm:ss") + "] THREAD: " + e.Exception + "\r\n"); } catch { }
            };

            if (Array.IndexOf(args, "--self-test") >= 0)
            {
                Console.WriteLine("FM13RD1618 ReaderProtocol 自检…");
                foreach (var l in ReaderProtocol.SelfTest()) Console.WriteLine("  " + l);
                return;
            }
            bool headless = Array.IndexOf(args, "--headless") >= 0;
            using (var mutex = new Mutex(true, MutexName, out bool createdNew))
            {
                if (!createdNew)
                {
                    MessageBox.Show("FM13RD1618 功率校准台已在运行。\n请在任务栏中查找已打开的窗口。",
                        "FM13RD1618 功率校准台", MessageBoxButtons.OK, MessageBoxIcon.Information);
                    return;
                }

                Application.EnableVisualStyles();
                Application.SetCompatibleTextRenderingDefault(false);
                var form = new MainForm(headless);
                // 构造函数中启动失败（HTTP 服务起不来）时 Close() 在句柄创建前会直接 Dispose 窗体，
                // 对已释放窗体调 Application.Run 会抛 ObjectDisposedException——跳过消息循环直接退出
                if (form.IsDisposed) return;
                Application.Run(form);
            }
        }
    }
}
