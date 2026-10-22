/* ============================================================
   FM13RD1618 功率校准台 — 功率遍历选项卡
   穷举寄存器组合（SCDAC×LPF×RES×FIR）实测输出功率，
   生成校准参考表 CSV（断点续测 journal），散点图直观展示
   各寄存器对输出功率的影响。
   ============================================================ */
(function () {
  "use strict";

  const $ = id => document.getElementById(id);
  let chart = null;
  let pollTimer = null;
  let lastPoints = [];      // 最近一次渲染的数据（{s,l,r,f,power,freq}）
  let lastCount = -1;       // 数据量变化检测（运行中轮询增量刷新）

  const dark = () => document.body.dataset.theme === "dark";
  const themeColor = () => dark()
    ? { text: "#8ea0b5", line: "#2a3542", grid: "#1c2630", accent: "#4cc2ff" }
    : { text: "#5b6b7b", line: "#dde4ea", grid: "#eef2f6", accent: "#0f7fd6" };

  const fmtHex = v => "0x" + (v & 0x7F).toString(16).toUpperCase().padStart(2, "0");
  const parseHexOrDec = s => {
    s = String(s || "").trim();
    if (/^0x[0-9a-fA-F]+$/.test(s)) return parseInt(s, 16);
    if (/^[0-9]+$/.test(s)) return parseInt(s, 10);
    return NaN;
  };
  const fmtEta = sec => {
    if (!isFinite(sec) || sec <= 0) return "--";
    sec = Math.round(sec);
    const h = Math.floor(sec / 3600), m = Math.floor((sec % 3600) / 60), s = sec % 60;
    return (h > 0 ? h + ":" : "") + String(m).padStart(2, "0") + ":" + String(s).padStart(2, "0");
  };

  function initSweepUI() {
    // 参数初值：从后端当前 [Sweep] 配置加载
    Api.get("/api/sweep/status").then(r => {
      if (!r.ok || !r.data || !r.data.params) return;
      applyParams(r.data.params);
      updateTableInfo(r.data.table || {});
      updatePreview();
    });
    // 任一遍历参数变化 → 实时刷新总点数预览
    ["sweepFreq", "sweepFirMin", "sweepFirMax", "sweepFirStep",
     "sweepScdac", "sweepLpf", "sweepRes", "sweepMeasureCnt",
     "sweepSettleMs", "sweepPwrHigh", "sweepPwrLow", "sweepInterval"].forEach(id => {
      const el = $(id);
      if (el) { el.addEventListener("input", updatePreview); el.addEventListener("change", updatePreview); }
    });
    // 上下限勾选联动：切换输入框禁用状态
    $("sweepPwrHighEn").addEventListener("change", () => {
      $("sweepPwrHigh").disabled = !$("sweepPwrHighEn").checked;
      updatePreview();
    });
    $("sweepPwrLowEn").addEventListener("change", () => {
      $("sweepPwrLow").disabled = !$("sweepPwrLowEn").checked;
      updatePreview();
    });

    $("btnSweepStart").addEventListener("click", () => startSweep(false));
    $("btnSweepFresh").addEventListener("click", () => {
      if (!confirm("清空重测将删除参考表 journal 中已有数据，从零开始遍历。\n确定继续？")) return;
      startSweep(true);
    });
    $("btnSweepStop").addEventListener("click", async () => {
      await Api.post("/api/sweep/stop");
      App.toast("已请求停止（已测数据保留，可续测）", "warn");
    });
    $("btnSweepPause").addEventListener("click", async () => {
      const st = await Api.get("/api/sweep/status");
      if (st.ok && st.data && st.data.paused) await Api.post("/api/sweep/resume");
      else await Api.post("/api/sweep/pause");
    });
    $("btnSweepReload").addEventListener("click", async () => {
      const r = await Api.post("/api/sweep/reload");
      if (r.ok && r.data && r.data.ok) {
        App.toast("参考表已重新加载（" + r.data.points + " 点）", "ok");
        refreshNow();
      } else {
        App.toast("重新加载失败：" + ((r.data && r.data.error) || r.error || "未知错误"), "err");
      }
    });
    $("btnSweepImport").addEventListener("click", () => $("sweepFile").click());
    $("sweepFile").addEventListener("change", async e => {
      const file = e.target.files && e.target.files[0];
      if (!file) return;
      try {
        const text = await file.text();
        const r = await Api.post("/api/sweep/import", { content: text });
        if (r.ok && r.data && r.data.ok) {
          App.toast("参考表已导入（" + r.data.points + " 点）", "ok");
          refreshNow();
        } else {
          App.toast("导入失败：" + ((r.data && r.data.error) || r.error || "未知错误"), "err");
        }
      } catch (err) { App.toast("读取文件失败: " + err.message, "err"); }
      e.target.value = "";
    });
    $("btnSweepExport").addEventListener("click", exportCsv);

    ["sweepFilterScdac", "sweepFilterLpf", "sweepFilterRes"].forEach(id =>
      $(id).addEventListener("change", () => renderChart(lastPoints)));
    $("sweepZoomReset").addEventListener("click", resetZoom);

    chart = echarts.init($("sweepChart"));
    window.addEventListener("resize", () => chart && chart.resize());
    pollTimer = setInterval(poll, 900);
    poll();
  }

  function applyParams(p) {
    if (p.freqMhz != null) $("sweepFreq").value = p.freqMhz;
    if (p.firMin != null) $("sweepFirMin").value = "0x" + (p.firMin & 0x7F).toString(16).toUpperCase().padStart(2, "0");
    if (p.firMax != null) $("sweepFirMax").value = "0x" + (p.firMax & 0x7F).toString(16).toUpperCase().padStart(2, "0");
    if (p.firStep != null) $("sweepFirStep").value = p.firStep;
    if (p.measureCnt != null) $("sweepMeasureCnt").value = p.measureCnt;
    if (p.settleMs != null) $("sweepSettleMs").value = p.settleMs;
    if (p.pwrHighEnable != null) { $("sweepPwrHighEn").checked = !!p.pwrHighEnable; $("sweepPwrHigh").disabled = !p.pwrHighEnable; }
    if (p.pwrHigh != null) $("sweepPwrHigh").value = p.pwrHigh;
    if (p.pwrLowEnable != null) { $("sweepPwrLowEn").checked = !!p.pwrLowEnable; $("sweepPwrLow").disabled = !p.pwrLowEnable; }
    if (p.pwrLow != null) $("sweepPwrLow").value = p.pwrLow;
    if (p.intervalMs != null) $("sweepInterval").value = p.intervalMs;
    if (p.scdacList != null) $("sweepScdac").value = p.scdacList || "";
    if (p.lpfList != null) $("sweepLpf").value = p.lpfList || "";
    if (p.resList != null) $("sweepRes").value = p.resList || "";
  }

  async function startSweep(fresh) {
    const freq = parseFloat($("sweepFreq").value);
    const firMin = parseHexOrDec($("sweepFirMin").value);
    const firMax = parseHexOrDec($("sweepFirMax").value);
    const firStep = parseInt($("sweepFirStep").value, 10);
    if (isNaN(freq) || freq < 840 || freq > 960) { App.toast("遍历频率无效（840~960 MHz）", "err"); return; }
    if (isNaN(firMin) || isNaN(firMax) || firMin < 0 || firMax > 0x7F || firMin > firMax) {
      App.toast("FIR 范围无效（0x00~0x7F 且 起始≤终止）", "err"); return;
    }
    if (isNaN(firStep) || firStep < 1) { App.toast("FIR 步进无效（≥1）", "err"); return; }
    // 档位框空 = 显式全档（所见即所得）：不依赖 ini 里的残留列表，避免"空框却按 ini 单档跑"的歧义
    const fullList = n => Array.from({ length: n + 1 }, (_, i) => i).join(",");
    const body = {
      freqMhz: freq, firMin: firMin, firMax: firMax, firStep: firStep,
      scdacList: $("sweepScdac").value.trim() || fullList(3),
      lpfList: $("sweepLpf").value.trim() || fullList(3),
      resList: $("sweepRes").value.trim() || fullList(15),
      measureCnt: parseInt($("sweepMeasureCnt").value, 10) || 1,
      settleMs: Math.max(0, parseInt($("sweepSettleMs").value, 10) || 0),
      pwrHighEnable: $("sweepPwrHighEn").checked,
      pwrHigh: parseFloat($("sweepPwrHigh").value),
      pwrLowEnable: $("sweepPwrLowEn").checked,
      pwrLow: parseFloat($("sweepPwrLow").value),
      intervalMs: parseInt($("sweepInterval").value, 10) || 0,
      fresh: fresh
    };
    const highEn = body.pwrHighEnable, lowEn = body.pwrLowEnable;
    if ((highEn && isNaN(body.pwrHigh)) || (lowEn && isNaN(body.pwrLow))) { App.toast("功率上限/下限数值无效", "err"); return; }
    if (highEn && lowEn && body.pwrLow >= body.pwrHigh) { App.toast("功率下限必须小于功率上限", "err"); return; }
    const r = await Api.post("/api/sweep/start", body);
    if (r.ok && r.data && r.data.ok) {
      App.toast(fresh ? "已清空并开始遍历（共 " + r.data.total + " 点）"
        : "遍历已开始（共 " + r.data.total + " 点" +
          (r.data.resumed > 0 ? "，续测跳过 " + r.data.resumed + " 点" : "") + "）", "ok");
      // 回读实际生效参数（含落盘的档位列表），保证界面与运行一致
      const st = await Api.get("/api/sweep/status");
      if (st.ok && st.data && st.data.params) applyParams(st.data.params);
      updatePreview();
    } else {
      App.toast("遍历启动失败：" + ((r.data && r.data.error) || r.error || "未知错误"), "err");
    }
  }

  /* 开始前实时预览总点数：空框按全档计，与后端语义一致 */
  function updatePreview() {
    const el = $("sweepPreview");
    if (!el) return;
    const firMin = parseHexOrDec($("sweepFirMin").value);
    const firMax = parseHexOrDec($("sweepFirMax").value);
    const firStep = Math.max(1, parseInt($("sweepFirStep").value, 10) || 1);
    const parseList = (s, max) => {
      s = String(s || "").trim();
      if (!s) return null;
      const arr = s.split(/[,;，；]/).map(x => parseInt(x, 10)).filter(v => !isNaN(v) && v >= 0 && v <= max);
      return arr.length ? Array.from(new Set(arr)) : null;
    };
    const sL = parseList($("sweepScdac").value, 3) || [0, 1, 2, 3];
    const lL = parseList($("sweepLpf").value, 3) || [0, 1, 2, 3];
    const rL = parseList($("sweepRes").value, 15) || Array.from({ length: 16 }, (_, i) => i);
    if (isNaN(firMin) || isNaN(firMax) || firMin < 0 || firMax > 0x7F || firMin > firMax || firStep < 1) {
      el.textContent = "将遍历：—（FIR 范围无效）";
      return;
    }
    const firN = Math.floor((firMax - firMin) / firStep) + 1;
    const total = sL.length * lL.length * rL.length * firN;
    const minutes = Math.max(1, Math.round(total * 1.2 / 60));
    el.textContent = "将遍历 " + total + " 点（SCDAC×" + sL.length + " × LPF×" + lL.length +
      " × RES×" + rL.length + " × FIR×" + firN + "），预计约 " + minutes + " 分钟（按 ~1.2 秒/点估算）";
  }

  async function poll() {
    let r;
    try { r = await Api.get("/api/sweep/status"); } catch (e) { return; }
    if (!r.ok || !r.data) return;
    const d = r.data;
    renderStatus(d);
    const cnt = d.table ? d.table.points : 0;
    // 数据量变化（遍历中逐点增长 / 导入后刷新）时拉取全量点集
    if (cnt !== lastCount) {
      lastCount = cnt;
      const p = await Api.get("/api/sweep/points");
      if (p.ok && p.data) { lastPoints = p.data; renderTable(lastPoints); renderChart(lastPoints); }
    }
  }

  function refreshNow() { lastCount = -1; poll(); }

  function renderStatus(d) {
    const st = $("sweepState");
    const running = !!d.running, paused = !!d.paused;
    $("btnSweepStart").disabled = running;
    $("btnSweepFresh").disabled = running;
    $("btnSweepStop").disabled = !running;
    $("btnSweepPause").disabled = !running;
    $("btnSweepPause").textContent = paused ? "▶ 继续" : "⏸ 暂停";
    $("btnSweepImport").disabled = running;

    if (running) {
      st.textContent = paused ? "已暂停（" + d.done + "/" + d.total + "）" : "遍历中… " + d.done + "/" + d.total;
      st.className = "test-result " + (paused ? "warn" : "run");
    } else if (d.lastError) {
      st.textContent = "已停止：" + d.lastError;
      st.className = "test-result err";
    } else if (d.done >= d.total && d.done > 0) {
      st.textContent = "完成（" + d.done + " 点）";
      st.className = "test-result ok";
    } else {
      st.textContent = "就绪";
      st.className = "test-result";
    }

    const pct = Math.max(0, Math.min(100, d.pct || 0));
    $("sweepProgressFill").style.width = pct + "%";
    const skipInfo = ((d.skippedHigh || 0) + (d.skippedCold || 0)) > 0
      ? "  已跳过组合 " + ((d.skippedHigh || 0) + (d.skippedCold || 0)) + "（超上限 " + (d.skippedHigh || 0) + " / 低于下限 " + (d.skippedCold || 0) + "）" : "";
    $("sweepProgressText").textContent = running
      ? "进度 " + pct.toFixed(1) + "%（" + d.done + "/" + d.total + "）  当前: " + (d.current || "-") +
        "  剩余约 " + fmtEta(d.etaSec) + skipInfo
      : "未运行（参考表 " + ((d.table && d.table.points) || 0) + " 点）" + skipInfo;
    updateTableInfo(d.table || {});
  }

  function updateTableInfo(t) {
    $("sweepTableInfo").textContent = "参考表：" + (t.path || "-") + "（" + (t.points || 0) + " 点，程序启动自动加载；校准可直接查表）";
  }

  function renderTable(pts) {
    const tbody = $("sweepTable").querySelector("tbody");
    // 最近 150 点倒序显示（最新在最上）
    const show = pts.slice(-150).reverse();
    tbody.innerHTML = show.map((p, i) =>
      "<tr>" +
      "<td class='dim'>" + (pts.length - i) + "</td>" +
      "<td>" + p.s + "</td><td>" + p.l + "</td><td>" + p.r + "</td>" +
      "<td class='dim'>" + fmtHex(p.f) + "</td>" +
      "<td>" + p.power.toFixed(2) + "</td>" +
      "</tr>").join("");
  }

  /* 筛选器选项按数据动态生成（值 -1 = 全部） */
  function fillFilters(pts) {
    const mk = (id, vals) => {
      const sel = $(id);
      const cur = sel.value;
      sel.innerHTML = "<option value='-1'>全部</option>" +
        vals.map(v => "<option value='" + v + "'>" + v + "</option>").join("");
      if (vals.map(String).includes(cur)) sel.value = cur;
    };
    mk("sweepFilterScdac", [...new Set(pts.map(p => p.s))].sort((a, b) => a - b));
    mk("sweepFilterLpf", [...new Set(pts.map(p => p.l))].sort((a, b) => a - b));
    mk("sweepFilterRes", [...new Set(pts.map(p => p.r))].sort((a, b) => a - b));
  }

  /* 当前缩放状态（优先取用户拖出的数值窗口 startValue/endValue，否则百分比）；
     全量显示返回 null——图表重建时不携带，保持默认全量 */
  function currentZoom() {
    if (!chart) return null;
    try {
      const dz = chart.getOption().dataZoom;
      if (!dz || !dz.length) return null;
      const st = dz.map(z => ({ start: z.start, end: z.end, startValue: z.startValue, endValue: z.endValue }));
      const isFull = st.every(z => (z.start == null || z.start <= 0) && (z.end == null || z.end >= 100) &&
        z.startValue == null && z.endValue == null);
      return isFull ? null : st;
    } catch (e) { return null; }
  }

  /* 一键恢复默认：横纵轴 dataZoom 复位到 0~100% */
  function resetZoom() {
    if (!chart) return;
    [0, 1].forEach(i => {
      try { chart.dispatchAction({ type: "dataZoom", start: 0, end: 100, dataZoomIndex: i }); } catch (e) { }
    });
  }

  function renderChart(pts) {
    if (!chart) return;
    const t = themeColor();
    const prevZoom = currentZoom();   // 用户缩放状态跨数据刷新/筛选保留；未调整过=null 即默认全量
    fillFilters(pts);
    const fs = parseInt($("sweepFilterScdac").value, 10);
    const fl = parseInt($("sweepFilterLpf").value, 10);
    const fr = parseInt($("sweepFilterRes").value, 10);
    const data = pts
      .filter(p => (fs < 0 || p.s === fs) && (fl < 0 || p.l === fl) && (fr < 0 || p.r === fr))
      .map(p => ({
        value: [p.f, p.power, p.r],   // 第 3 维 = RES 档，供 visualMap 着色
        combo: "SCDAC=" + p.s + " LPF=" + p.l + " RES=" + p.r + "h FIR=" + fmtHex(p.f)
      }));
    const dzOpt = i => {
      const base = { filterMode: "none", borderColor: t.line, backgroundColor: "transparent",
        fillerColor: dark() ? "rgba(76,194,255,0.18)" : "rgba(15,127,214,0.14)",
        handleStyle: { color: t.accent, borderColor: t.accent },
        moveHandleStyle: { color: t.line }, emphasis: { handleStyle: { borderColor: t.accent } },
        textStyle: { color: t.text, fontSize: 10 },
        dataBackground: { lineStyle: { color: t.grid }, areaStyle: { color: t.grid } },
        selectedDataBackground: { lineStyle: { color: t.accent }, areaStyle: { color: t.accent } } };
      return base;   // 缩放窗口在 setOption 后经 dispatchAction 恢复（见 renderChart 末尾）
    };
    const restore = [];   // setOption 完成后经 dispatchAction 恢复用户缩放（交互路径，行为与手动拖动一致）
    chart.setOption({
      animation: false,
      dataZoom: [
        Object.assign({ type: "slider", xAxisIndex: 0, height: 16, bottom: 6 }, dzOpt(0)),
        Object.assign({ type: "slider", yAxisIndex: 0, width: 16, right: 6 }, dzOpt(1)),
        // 滚轮缩放 X；Shift+滚轮缩放 Y（单轴 inside：双轴 inside 共享一个窗口会联动污染两轴）
        { type: "inside", xAxisIndex: 0, filterMode: "none", zoomOnMouseWheel: true, moveOnMouseWheel: true },
        { type: "inside", yAxisIndex: 0, filterMode: "none", zoomOnMouseWheel: "shift", moveOnMouseWheel: "shift" }
      ],
      grid: { left: 56, right: 80, top: 40, bottom: 62 },
      tooltip: {
        trigger: "item",
        formatter: p => p.data.combo + "<br/>功率 <b>" + p.data.value[1].toFixed(2) + " dBm</b>"
      },
      visualMap: {
        type: "continuous", min: 0, max: 15, dimension: 2, right: 32, top: "middle",
        text: ["RES 15", "RES 0"], calculable: true,
        inRange: { color: ["#f5a623", "#4cc2ff", "#6f42c1"] },
        textStyle: { color: t.text, fontSize: 11 }
      },
      xAxis: {
        type: "value", name: "FIR 数字增益码 (0x0D44)", min: 0, max: 127,
        axisLine: { lineStyle: { color: t.line } }, axisLabel: { color: t.text, formatter: v => "0x" + v.toString(16).toUpperCase() },
        splitLine: { lineStyle: { color: t.grid } }
      },
      yAxis: {
        type: "value", name: "输出功率 (dBm)", scale: true,
        axisLine: { lineStyle: { color: t.line } }, axisLabel: { color: t.text },
        splitLine: { lineStyle: { color: t.grid } }
      },
      series: [{
        type: "scatter", symbolSize: 6, data: data,
        itemStyle: { opacity: 0.85 }
      }]
    }, true);
    // 图表已按默认全量重建：此处恢复用户缩放窗口（未调整过则无操作，保持默认显示）
    if (prevZoom) {
      [0, 1].forEach(i => {
        const z = prevZoom[i];
        if (!z) return;
        const act = { type: "dataZoom", dataZoomIndex: i };
        if (i === 0 && z.startValue != null) { act.startValue = z.startValue; act.endValue = z.endValue; }   // X：精确数值窗口
        else { act.start = z.start; act.end = z.end; }                                                       // Y：百分比窗口
        try { chart.dispatchAction(act); } catch (e) { }
      });
    }
  }

  async function exportCsv() {
    const r = await Api.get("/api/sweep/export");
    if (!r.ok || !r.data || !r.data.content) { App.toast("导出失败或参考表为空", "err"); return; }
    if (!r.data.points) { App.toast("参考表为空，暂无可导出数据", "warn"); return; }
    const ts = new Date().toISOString().replace(/[-:T]/g, "").slice(0, 14);
    Api.download("FM13RD1618SweepTable_" + ts + ".csv", "\uFEFF" + r.data.content, "text/csv;charset=utf-8");
    App.toast("参考表已导出（" + r.data.points + " 点）", "ok");
  }

  document.addEventListener("DOMContentLoaded", initSweepUI);
})();
