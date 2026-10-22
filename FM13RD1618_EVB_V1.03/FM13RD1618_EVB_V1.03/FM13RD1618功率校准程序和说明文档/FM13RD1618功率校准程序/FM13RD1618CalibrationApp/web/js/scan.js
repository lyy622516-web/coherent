/* ============================================================
   FM13RD1618 功率校准台 — 功率扫描选项卡
   逐档测量各功率点输出功率，表格 + ECharts 展示「设定功率 ↔ 实际输出」。
   测量时序与校准一致（写寄存器→开场→等待→测量→关场）。
   ============================================================ */
(function () {
  "use strict";

  const $ = id => document.getElementById(id);
  const fmtHex32 = v => "0x" + (v >>> 0).toString(16).toUpperCase().padStart(8, "0");
  let chart = null;
  let pollTimer = null;
  let lastPoints = [];

  const dark = () => document.body.dataset.theme === "dark";
  const themeColor = () => dark()
    ? { text: "#8ea0b5", line: "#2a3542", grid: "#1c2630", accent: "#4cc2ff", ok: "#2ea043", err: "#f85149", ideal: "#d29922" }
    : { text: "#5b6b7b", line: "#dde4ea", grid: "#eef2f6", accent: "#0f7fd6", ok: "#2ea043", err: "#e5484d", ideal: "#b8860b" };

  function initScanUI() {
    // 默认参数取当前配置（频率点/功率范围/步进）
    Api.get("/api/config").then(r => {
      if (!r.ok) return;
      const c = r.data;
      if (c.freqPoints && c.freqPoints.length) $("scanFreq").value = c.freqPoints[0];
      $("scanPwrMin").value = c.pwrMin;
      $("scanPwrMax").value = c.pwrMax;
      if (c.pwrStep) $("scanStep").value = String(c.pwrStep);
    });

    $("btnScanStart").addEventListener("click", async () => {
      const freq = parseFloat($("scanFreq").value);
      const pmin = parseFloat($("scanPwrMin").value);
      const pmax = parseFloat($("scanPwrMax").value);
      const step = parseFloat($("scanStep").value);
      if (isNaN(freq) || freq < 840 || freq > 960) { App.toast("扫描频率无效（840~960 MHz）", "err"); return; }
      if (isNaN(pmin) || isNaN(pmax) || pmin >= pmax) { App.toast("功率范围无效（下限须小于上限）", "err"); return; }
      const r = await Api.post("/api/scan/start", { freqMhz: freq, pwrMin: pmin, pwrMax: pmax, step: step });
      if (r.ok && r.data && r.data.started) App.toast("扫描已开始", "ok");
      else App.toast("扫描启动失败：" + ((r.data && r.data.error) || r.error || "未知错误"), "err");
    });
    $("btnScanStop").addEventListener("click", async () => {
      await Api.post("/api/scan/stop");
      App.toast("已请求停止扫描", "warn");
    });
    $("btnScanExport").addEventListener("click", exportCsv);

    chart = echarts.init($("scanChart"));
    window.addEventListener("resize", () => chart && chart.resize());
    pollTimer = setInterval(poll, 700);
    poll();
  }

  async function poll() {
    let r;
    try { r = await Api.get("/api/scan/status"); } catch (e) { return; }
    if (!r.ok || !r.data) return;
    const d = r.data;
    const st = $("scanState");
    if (d.running) {
      st.textContent = "扫描中… 已测 " + d.count + " 点";
      st.className = "test-result run";
      $("btnScanStart").disabled = true;
      $("btnScanStop").disabled = false;
    } else {
      st.textContent = d.count > 0 ? "完成，共 " + d.count + " 点" : "就绪";
      st.className = "test-result " + (d.count > 0 ? "ok" : "");
      $("btnScanStart").disabled = false;
      $("btnScanStop").disabled = true;
    }
    if (d.points && d.points.length !== lastPoints.length) {
      lastPoints = d.points;
      renderTable(d.points);
      renderChart(d.points);
    }
  }

  function renderTable(pts) {
    const tbody = $("scanTable").querySelector("tbody");
    tbody.innerHTML = pts.map((p, i) =>
      "<tr>" +
      "<td class='dim'>" + (i + 1) + "</td>" +
      "<td>" + p.target.toFixed(1) + "</td>" +
      "<td>" + p.measured.toFixed(2) + "</td>" +
      "<td" + (Math.abs(p.err) > 1 ? " class='err'" : " class='ok'") + ">" + (p.err >= 0 ? "+" : "") + p.err.toFixed(2) + "</td>" +
      "<td class='dim'>" + ((p.res >>> 4) & 0xF) + "h</td>" +
      "<td class='dim'>" + ((p.lpf >>> 4) & 0x3) + "</td>" +
      "<td class='dim'>" + ((p.scdac >>> 8) & 0x3) + "</td>" +
      "<td class='dim'>0x" + (p.fir & 0x7F).toString(16).toUpperCase() + "</td>" +
      "</tr>").join("");
  }

  function renderChart(pts) {
    if (!chart) return;
    const t = themeColor();
    const targets = pts.map(p => p.target);
    const measured = pts.map(p => p.measured);
    const lo = Math.min(...targets, ...measured) - 2, hi = Math.max(...targets, ...measured) + 2;
    chart.setOption({
      animation: false,
      grid: { left: 56, right: 24, top: 36, bottom: 42 },
      tooltip: { trigger: "axis", valueFormatter: v => v != null ? Number(v).toFixed(2) + " dBm" : "-" },
      legend: { data: ["实际输出", "设定功率", "理想线 y=x"], textStyle: { color: t.text, fontSize: 11 }, top: 4 },
      xAxis: { type: "value", name: "设定功率 (dBm)", min: lo, max: hi, axisLine: { lineStyle: { color: t.line } }, axisLabel: { color: t.text }, splitLine: { lineStyle: { color: t.grid } } },
      yAxis: { type: "value", name: "输出功率 (dBm)", min: lo, max: hi, axisLine: { lineStyle: { color: t.line } }, axisLabel: { color: t.text }, splitLine: { lineStyle: { color: t.grid } } },
      series: [
        {
          name: "实际输出", type: "line", data: pts.map(p => [p.target, p.measured]),
          symbol: "circle", symbolSize: 7, itemStyle: { color: t.accent }, lineStyle: { color: t.accent, width: 2 },
          label: { show: pts.length <= 20, color: t.text, fontSize: 10, formatter: p => p.data[1].toFixed(1), position: "top" }
        },
        {
          name: "设定功率", type: "scatter", data: pts.map(p => [p.target, p.target]),
          symbol: "triangle", symbolSize: 6, itemStyle: { color: t.ok }
        },
        {
          name: "理想线 y=x", type: "line", data: [[lo, lo], [hi, hi]],
          symbol: "none", lineStyle: { color: t.ideal, type: "dashed", width: 1 }, itemStyle: { color: t.ideal }
        }
      ]
    }, true);
  }

  function exportCsv() {
    if (!lastPoints.length) { App.toast("暂无扫描数据", "warn"); return; }
    const head = "TargetDbM,MeasuredDbM,ErrorDb,RegC46,RegC45,RegC44,RegD44";
    const lines = lastPoints.map(p => [
      p.target.toFixed(2), p.measured.toFixed(2), p.err.toFixed(2),
      fmtHex32(p.res), fmtHex32(p.lpf), fmtHex32(p.scdac), fmtHex32(p.fir)
    ].join(","));
    Api.download("FM13RD1618_PowerScan.csv", "\uFEFF" + head + "\n" + lines.join("\n"), "text/csv;charset=utf-8");
    App.toast("扫描数据已导出", "ok");
  }

  document.addEventListener("DOMContentLoaded", initScanUI);
})();
