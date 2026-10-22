/* ============================================================
   FM13RD1618 功率校准台 — API 封装
   原型阶段走 Mock 路由；后端接入后切换为真实 HTTP（同源 fetch）。
   ============================================================ */
(function () {
  "use strict";

  function parseQuery(path) {
    const i = path.indexOf("?");
    if (i < 0) return { path: path, query: {} };
    const q = {};
    path.slice(i + 1).split("&").forEach(pair => {
      const kv = pair.split("=");
      if (kv[0]) q[decodeURIComponent(kv[0])] = decodeURIComponent(kv[1] || "");
    });
    return { path: path.slice(0, i), query: q };
  }

  /* 模式判定：页面经 http(s) 加载（exe 内 WebView2 同源）→ 恒为真实后端，不做探测降级，
     避免 fetch 探测受环境（代理等）干扰而误入 Mock，导致"配置/ini 不可用"的假象；
     仅浏览器直开 file:// 才进入 Mock（原型预览）。 */
  async function init() {
    const viaHttp = location.protocol === "http:" || location.protocol === "https:";
    if (viaHttp) {
      useMock = false;
      window.__MOCK__ = false;
    } else {
      useMock = true;
      window.__MOCK__ = true;
      applyMockBanner();
    }
    _resolveReady();
  }

  /* 模拟模式标记：显示醒目横幅，避免把 mock 环境误判为真实配置问题 */
  function applyMockBanner() {
    try {
      let b = document.getElementById("mockModeBanner");
      if (!b) {
        b = document.createElement("div");
        b.id = "mockModeBanner";
        b.style.cssText = "position:fixed;top:0;left:0;right:0;z-index:99999;background:#a00;color:#fff;" +
          "font-size:13px;font-weight:600;text-align:center;padding:4px 10px;cursor:pointer;";
        b.title = "点击关闭";
        b.addEventListener("click", () => b.remove());
        document.body.appendChild(b);
      }
      b.textContent = "⚠ 模拟模式：未连接到软件后端，当前为内置演示数据（配置/ini 均不可用）。请通过 FM13RD1618CalibrationApp.exe 使用本工具；若已在运行，请关闭本浏览器页面重新打开。";
    } catch (e) { /* 横幅失败不影响功能 */ }
  }

  let useMock = true;

  /* 就绪门闩：init 判定完成前，各模块的首次请求一律等待，避免竞态拿到 mock 数据渲染 */
  let _resolveReady;
  const readyPromise = new Promise(r => { _resolveReady = r; });

  async function mockRequest(method, path, body) {
    const { path: p, query } = parseQuery(path);
    const key = method + " " + p;
    const handler = window.Mock.routes[key];
    if (!handler) return { ok: false, error: "Mock 无此路由: " + key, code: 404 };
    return new Promise(resolve => handler(resolve, body, query));
  }

  async function realRequest(method, path, body) {
    const opts = { method: method, headers: {} };
    if (body !== undefined) {
      opts.headers["Content-Type"] = "application/json";
      opts.body = JSON.stringify(body);
    }
    const res = await fetch(path, opts);
    return res.json();
  }

  const Api = {
    init: init,
    ready: readyPromise,
    get: function (path) {
      return useMock ? mockRequest("GET", path, undefined) : realRequest("GET", path, undefined);
    },
    post: function (path, body) {
      return useMock ? mockRequest("POST", path, body || {}) : realRequest("POST", path, body || {});
    },
    /* 下载（原型：前端 Blob；后端接入后改为后端生成文件流） */
    download: function (filename, content, mime) {
      const blob = new Blob([content], { type: mime || "text/plain;charset=utf-8" });
      const url = URL.createObjectURL(blob);
      const a = document.createElement("a");
      a.href = url;
      a.download = filename;
      document.body.appendChild(a);
      a.click();
      document.body.removeChild(a);
      URL.revokeObjectURL(url);
    }
  };

  window.Api = Api;
})();
