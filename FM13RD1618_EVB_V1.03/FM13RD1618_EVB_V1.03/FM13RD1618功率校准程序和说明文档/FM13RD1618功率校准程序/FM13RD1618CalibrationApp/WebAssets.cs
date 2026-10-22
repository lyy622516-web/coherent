using System;
using System.IO;
using System.IO.Compression;

namespace FM13RD1618CalibrationApp
{
    /// <summary>
    /// Web 前端资源定位：
    /// 常规构建（输出目录带 web\ 文件夹）直接使用输出目录；
    /// 单文件发布（IncludeWebContent=false，web 以 web.zip 内嵌进 exe）时
    /// 解压到 %LOCALAPPDATA%\FM13RD1618CalibrationApp\web 后使用。
    /// </summary>
    internal static class WebAssets
    {
        private const string ZipResourceName = "FM13RD1618CalibrationApp.web.zip";
        private static string _cached;

        public static string EnsureWebRoot()
        {
            if (_cached != null) return _cached;
            // 1) exe 旁边有 web\index.html（开发/常规构建）
            string local = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "web");
            if (File.Exists(Path.Combine(local, "index.html"))) { _cached = local; return local; }
            // 2) 单文件模式：解压内嵌 web.zip 到 LOCALAPPDATA（每次覆盖，保证与 exe 内嵌版本一致）
            string root = Path.Combine(
                Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
                "FM13RD1618CalibrationApp", "web");
            try
            {
                using (var s = typeof(WebAssets).Assembly.GetManifestResourceStream(ZipResourceName))
                {
                    if (s != null)
                    {
                        if (Directory.Exists(root)) Directory.Delete(root, true);
                        Directory.CreateDirectory(root);
                        using (var zip = new ZipArchive(s))
                            zip.ExtractToDirectory(root);
                    }
                }
            }
            catch { }
            _cached = File.Exists(Path.Combine(root, "index.html")) ? root : local;
            return _cached;
        }
    }
}
