/* ============================================================
   FM13RD1618 功率校准台 — 校准验证选项卡（[CalibTest]）
   校准完成后自动执行验证流程时（或用户手动开始时），程序自动切换本页；
   实时绘制 目标功率线（y=x）与 实际功率线，并列出各点误差与结论。
   提供手动控制按钮：开始验证 / 暂停·继续 / 终止。
   ============================================================ */
(function () {
  "use strict";

  const $ = id => document.getElementById(id);
  let chart = null;
  let pollTimer = null;
  let lastKey = "";          // 数据指纹（轮次+点数+结论），变化时重绘
  let autoSwitched = false;  // 本轮验证是否已自动切换过

  const dark = () => document.body.dataset.theme === "dark";
  const themeColor = () => dark()
    ? { text: "#8ea0b5", line: "#2a3542", grid: "#1c2630", accent: "#4cc2ff", ok: "#2ea043", err: "#f85149", ideal: "#d29922" }
    : { text: "#5b6b7b", line: "#dde4ea", grid: "#eef2f6", accent: "#0f7fd6", ok: "#1a7f37", err: "#cf222e", ideal: "#b8860b" };

  function initCalibTestUI() {
    chart = echarts.init($("calibTestChart"));
    window.addEventListener("resize", () => chart && chart.resize());
    // 手动控制：开始 / 暂停·继续 / 终止
    $("btnCtStart").addEventListener("click", async () => {
      // 防呆：未连接设备（或功率计未启用）→ 弹窗警告，不发起请求
      if (window.App && App.ensureConnected && !(await App.ensureConnected("calibtest"))) return;
      const r = await Api.post("/api/calibtest/start");
      if (!r.ok) { App.toast("验证启动失败: " + r.error, "err"); return; }
      if (r.data && r.data.ok === false) { App.toast(r.data.error || "无法开始验证", "warn"); return; }
      App.toast("校准验证已手动开始", "ok");
    });
    $("btnCtPause").addEventListener("click", async () => {
      if ($("btnCtPause").dataset.mode === "resume") {
        await Api.post("/api/calibtest/resume");
        App.toast("验证已继续", "ok");
      } else {
        await Api.post("/api/calibtest/pause");
        App.toast("验证已暂停", "warn");
      }
    });
    $("btnCtStop").addEventListener("click", async () => {
      await Api.post("/api/calibtest/abort");
      App.toast("校准验证已终止", "warn");
    });
    pollTimer = setInterval(poll, 600);
    poll();
  }

  async function poll() {
    let r;
    try { r = await Api.get("/api/calibtest/status"); } catch (e) { return; }
    if (!r.ok || !r.data) return;
    const d = r.data;

    // 验证开始 → 自动切换到本页。只要不在运行就复位标记，保证
    // 「每次校准结束进入验证（自动/手动）」都跳转，而不是只有第一次。
    if (d.running && !autoSwitched) {
      autoSwitched = true;
      // 极简模式不抢页：验证进度由极简运行页（功率审查中…）展示，切走会导致运行页轮询停更
      if (!document.body.classList.contains("simple-mode") && window.App && App.switchTab) {
        App.switchTab("calibtest");
        App.toast && App.toast("校准验证已开始，已切换到验证界面", "ok");
      }
    }
    if (!d.running) autoSwitched = false;

    renderStatus(d);
    const key = [d.round, (d.points || []).length, d.verdict, d.running, d.paused, d.done, (d.rounds || []).length].join("|");
    if (key !== lastKey) { lastKey = key; renderChart(d); renderTable(d); renderRounds(d); }
  }

  function renderStatus(d) {
    const st = $("ctState");
    if (d.running) {
      st.textContent = (d.paused ? "已暂停 · " : "") + "验证中 第 " + d.round + "/" + d.totalRounds + " 轮（已测 " + (d.points || []).length + " 点）";
      st.className = "test-result " + (d.paused ? "warn" : "run");
    } else if (d.done && d.aborted) {
      st.textContent = "验证已终止（报告回退为校准结果）";
      st.className = "test-result warn";
    } else if (d.done) {
      st.textContent = "验证完成：" + (d.verdict || "--") + "（" + (d.rounds || []).length + " 轮）";
      st.className = "test-result " + (d.verdict === "PASS" ? "ok" : "err");
    } else if (!d.enabled) {
      st.textContent = "未启用自动验证（ini [CalibTest] Enable=0，可点「开始验证」手动执行）";
      st.className = "test-result";
    } else {
      st.textContent = "待验证（校准完成后自动开始，也可手动开始）";
      st.className = "test-result";
    }
    $("ctErrWindow").textContent = "误差窗口 [" + d.errMin + ", " + d.errMax + "] dB" +
      (d.calibAgain ? " · 失败点自动重校准" : " · 失败点不重校准");

    // 手动控制按钮联动
    $("btnCtStart").disabled = !!d.running;
    $("btnCtPause").disabled = !d.running;
    $("btnCtStop").disabled = !d.running;
    $("btnCtPause").textContent = d.paused ? "▶ 继续" : "⏸ 暂停";
    $("btnCtPause").dataset.mode = d.paused ? "resume" : "pause";
    $("btnCtPause").classList.toggle("primary", !!d.paused);

    const pts = d.points || [];
    const pass = pts.filter(p => p.pass).length;
    const pct = pts.length ? Math.round(pass * 100 / pts.length) : 0;
    $("ctProgressFill").style.width = pct + "%";
    $("ctProgressFill").style.background = pts.length && pass === pts.length ? "var(--ok)" : "";
    $("ctProgressText").textContent = pts.length
      ? "本轮通过 " + pass + "/" + pts.length + "（" + pct + "%）" +
        (pts.length ? "，最大|误差| " + Math.max.apply(null, pts.map(p => Math.abs(p.err))).toFixed(2) + " dB" : "")
      : "本轮暂无数据";
  }

  function renderChart(d) {
    if (!chart) return;
    const t = themeColor();
    const pts = (d.points || []).filter(p => p.target != null && p.measured != null);
    const lo = pts.length ? Math.min.apply(null, pts.map(p => Math.min(p.target, p.measured))) - 2 : 0;
    const hi = pts.length ? Math.max.apply(null, pts.map(p => Math.max(p.target, p.measured))) + 2 : 40;
    const fit = pts.map(p => [p.target, p.measured]);
    const target = [[lo, lo], [hi, hi]];
    // 误差带（目标+errMin / 目标+errMax）随目标变化的两条参考线
    const bandLo = [[lo, lo + d.errMin], [hi, hi + d.errMin]];
    const bandHi = [[lo, lo + d.errMax], [hi, hi + d.errMax]];
    chart.setOption({
      animation: false,
      grid: { left: 60, right: 28, top: 44, bottom: 46 },
      tooltip: {
        trigger: "item",
        formatter: p => {
          const a = p.data;
          if (a.length === 2 && p.seriesName === "实际功率") {
            const err = a[1] - a[0];
            return "目标 " + a[0].toFixed(1) + " dBm<br/>实测 " + a[1].toFixed(2) + " dBm<br/>误差 <b>" +
              (err >= 0 ? "+" : "") + err.toFixed(2) + " dB</b>";
          }
          return p.seriesName + " " + a[0].toFixed(1) + " dBm";
        }
      },
      legend: { top: 6, textStyle: { color: t.text, fontSize: 11 }, data: ["实际功率", "目标功率", "误差上限", "误差下限"] },
      xAxis: {
        type: "value", name: "目标功率 (dBm)", min: lo, max: hi, scale: true,
        axisLine: { lineStyle: { color: t.line } }, axisLabel: { color: t.text }, splitLine: { lineStyle: { color: t.grid } },
        nameTextStyle: { color: t.text }
      },
      yAxis: {
        type: "value", name: "实测功率 (dBm)", min: lo, max: hi, scale: true,
        axisLine: { lineStyle: { color: t.line } }, axisLabel: { color: t.text }, splitLine: { lineStyle: { color: t.grid } },
        nameTextStyle: { color: t.text }
      },
      series: [
        { name: "目标功率", type: "line", data: target, symbol: "none", lineStyle: { color: t.ideal, type: "dashed", width: 1 }, itemStyle: { color: t.ideal } },
        { name: "误差上限", type: "line", data: bandHi, symbol: "none", lineStyle: { color: t.grid, type: "dotted", width: 1 }, itemStyle: { color: t.grid } },
        { name: "误差下限", type: "line", data: bandLo, symbol: "none", lineStyle: { color: t.grid, type: "dotted", width: 1 }, itemStyle: { color: t.grid } },
        {
          name: "实际功率", type: "line", data: fit, symbol: "circle", symbolSize: 7,
          lineStyle: { color: t.accent, width: 2 },
          itemStyle: { color: t.accent }
        },
        {
          name: "失败点", type: "scatter", data: pts.filter(p => !p.pass).map(p => [p.target, p.measured]),
          symbol: "circle", symbolSize: 12, itemStyle: { color: t.err, borderColor: "#fff", borderWidth: 1 }
        }
      ]
    }, true);
  }

  function renderTable(d) {
    const tb = $("calibTestTable").querySelector("tbody");
    const pts = d.points || [];
    if (!pts.length) { tb.innerHTML = "<tr><td colspan='5' class='dim'>暂无验证数据</td></tr>"; return; }
    tb.innerHTML = pts.map((p, i) =>
      "<tr>" +
      "<td class='dim'>" + (i + 1) + "</td>" +
      "<td>" + p.freq.toFixed(3) + "</td>" +
      "<td>" + p.target.toFixed(1) + "</td>" +
      "<td>" + (p.measured != null ? p.measured.toFixed(2) : "--") + "</td>" +
      "<td class='" + (p.pass ? "ok" : "err") + "'>" +
        (p.err != null ? (p.err >= 0 ? "+" : "") + p.err.toFixed(2) : "测量失败") + (p.pass ? "" : " ✗") + "</td>" +
      "</tr>").join("");
  }

  function renderRounds(d) {
    const el = $("ctRounds");
    const rs = d.rounds || [];
    if (!rs.length) { el.textContent = ""; return; }
    el.textContent = "各轮结论：" + rs.map(r => "第" + r.round + "轮 " + r.pass + "/" + r.total + (r.fail ? "（失败" + r.fail + "）" : "")).join("；");
  }

  document.addEventListener("DOMContentLoaded", initCalibTestUI);
})();
