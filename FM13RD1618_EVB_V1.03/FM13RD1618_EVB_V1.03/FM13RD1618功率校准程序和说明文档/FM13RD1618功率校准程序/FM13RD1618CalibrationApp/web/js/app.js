/* ============================================================
   FM13RD1618 功率校准台 — 主控逻辑
   ============================================================ */
(function () {
  "use strict";

  const $ = id => document.getElementById(id);
  const fmtHex32 = v => "0x" + (v >>> 0).toString(16).toUpperCase().padStart(8, "0");
  const fmtHex16 = v => "0x" + v.toString(16).toUpperCase().padStart(4, "0");

  /* 当前配置的误差带（后端判定口径），随 /api/config 刷新；所有前端达标判定统一用它 */
  let errBand = { min: -0.5, max: 0.5 };
  const inBand = e => e >= errBand.min && e <= errBand.max;

  /* ---------------- Toast ---------------- */
  function toast(msg, type) {
    const wrap = $("toastWrap");
    const el = document.createElement("div");
    el.className = "toast " + (type || "ok");
    el.textContent = msg;
    wrap.appendChild(el);
    setTimeout(() => { el.classList.add("out"); setTimeout(() => el.remove(), 320); }, 2600);
  }

  /* ---------------- 选项卡 ---------------- */
  function initTabs() {
    document.querySelectorAll(".tab-btn").forEach(btn => {
      btn.addEventListener("click", () => switchTab(btn.dataset.tab));
    });
    document.querySelectorAll("[data-goto]").forEach(btn => {
      btn.addEventListener("click", () => switchTab(btn.dataset.goto));
    });
  }
  /* 界面可选项（[UI]）：按 ini 配置显示/隐藏选项卡（默认隐藏「功率扫描」） */
  async function applyUiOptions() {
    try {
      const r = await Api.get("/api/config");
      if (!r.ok || !r.data) return;
      const show = !!(r.data.ui && r.data.ui.showScanTab);
      const btn = document.querySelector('.tab-btn[data-tab="scan"]');
      const page = $("tab-scan");
      if (btn) btn.hidden = !show;
      if (page) page.hidden = !show;
      if (!show && page && page.classList.contains("active")) switchTab("overview");
    } catch (e) { /* ignore */ }
  }

  function switchTab(name) {
    document.querySelectorAll(".tab-btn").forEach(b => b.classList.toggle("active", b.dataset.tab === name));
    document.querySelectorAll(".tab-page").forEach(p => p.classList.toggle("active", p.id === "tab-" + name));
    setTimeout(() => Charts.resizeAll(), 60);
    if (name === "report") refreshReport();
    if (name === "debug") refreshHistory();
  }

  /* ---------------- 主题 / 极简 / 时钟 ---------------- */
  function initAppearance() {
    const saved = localStorage.getItem("FM13RD1618_theme");
    if (saved) document.body.dataset.theme = saved;
    $("themeToggle").addEventListener("click", () => {
      const next = document.body.dataset.theme === "dark" ? "light" : "dark";
      document.body.dataset.theme = next;
      localStorage.setItem("FM13RD1618_theme", next);
      Charts.setTheme(next);
      Charts.resizeAll();
    });
    $("simpleModeToggle").addEventListener("click", () => {
      document.body.classList.toggle("simple-mode", $("simpleModeToggle").checked);
      updateSimpleUI();
      setTimeout(() => Charts.resizeAll(), 80);
    });
    setInterval(() => {
      const d = new Date();
      $("clock").textContent = d.toTimeString().slice(0, 8);
    }, 500);
  }

  /* ---------------- 通信测试 ---------------- */
  function initTestPanel() {
    $("btnTestReader").addEventListener("click", () => runTest("btnTestReader", "testReaderResult", "/api/test/reader"));
    $("btnTestMeter").addEventListener("click", () => runTest("btnTestMeter", "testMeterResult", "/api/test/meter"));
    $("btnConnectDevices").addEventListener("click", async () => {
      const r = await Api.post("/api/connect");
      if (!r.ok) { toast("连接请求失败: " + r.error, "err"); return; }
      const d = r.data;
      toast("读写器：" + d.readerDetail + "；功率计：" + d.meterDetail,
        (d.reader && d.meter) ? "ok" : ((d.reader || d.meter) ? "warn" : "err"));
      refreshStatus();
    });
    $("btnDisconnectDevices").addEventListener("click", async () => {
      const btn = $("btnDisconnectDevices");
      btn.disabled = true;
      try {
        const r = await Api.post("/api/disconnect");
        if (r.ok && r.data && r.data.ok) {
          toast("已断开：" + (r.data.detail || "读写器与功率计已断开"), "warn");
        } else {
          toast("断开失败：" + (r.data && r.data.error ? r.data.error : "未知错误"), "err");
        }
      } catch (e) {
        toast("请求异常：" + e.message, "err");
      } finally {
        btn.disabled = false;
        refreshStatus();
      }
    });
  }
  async function runTest(btnId, resId, url) {
    const btn = $(btnId), res = $(resId);
    btn.disabled = true;
    res.textContent = "测试中…";
    res.className = "test-result run";
    try {
      const r = await Api.post(url);
      if (r.ok) {
        res.textContent = r.data.detail || (r.data.ok ? "正常" : "失败");
        res.className = "test-result " + (r.data.ok ? "ok" : "err");
      } else {
        res.textContent = "请求失败: " + r.error;
        res.className = "test-result err";
      }
    } catch (e) {
      res.textContent = "异常: " + e.message;
      res.className = "test-result err";
    } finally {
      btn.disabled = false;
    }
  }

  /* ---------------- 状态轮询 ---------------- */
  async function pollStatus() {
    const r = await Api.get("/api/status");
    if (!r.ok) return;
    const s = r.data;
    setInd("indReader", s.readerConnected, s.readerCom);
    if (s.meterEnabled === false) {
      // 功率计未启用：指示灯与徽标显示「未启用」
      setInd("indMeter", false, "功率计未启用");
      $("ovMeterAddr").textContent = "--（未启用）";
      const mb = $("ovMeterBadge");
      mb.textContent = "未启用";
      mb.className = "badge warn";
    } else {
      setInd("indMeter", s.meterConnected, (s.meterType === "N1911A" ? "N1911A" : s.meterType) + (s.meterAddr ? " · " + s.meterAddr.slice(0, 24) : ""));
      $("ovMeterAddr").textContent = s.meterAddr || "--";
      setBadge("ovMeterBadge", s.meterConnected, "已连接", "未连接");
    }
    // 顶栏按钮联动：整体已连接 → 「连接设备」置灰；未连接 → 「断开连接」置灰
    const dc = s.deviceConnected;
    $("btnConnectDevices").disabled = !!dc;
    $("btnDisconnectDevices").disabled = !dc;
    $("ovReaderCom").textContent = s.readerCom;
    $("ovMeterLoss").textContent = (s.lineLoss >= 0 ? "+" : "") + s.lineLoss + " dB";
    setBadge("ovReaderBadge", s.readerConnected, "已连接", "未连接");
  }
  function setBadge(id, on, onText, offText) {
    const el = $(id);
    el.textContent = on ? onText : offText;
    el.className = "badge " + (on ? "ok" : "err");
  }
  function setInd(id, on, val) {
    const el = $(id);
    el.querySelector(".dot").className = "dot " + (on ? "on" : "off");
    el.querySelector(".dev-val").textContent = val;
  }

  /* ---------------- 概览配置摘要 ---------------- */
  async function renderOverview() {
    const r = await Api.get("/api/config");
    if (!r.ok) return;
    const c = r.data;
    // 刷新全局误差带（前端所有达标判定与后端配置一致）
    if (c.errMin != null && c.errMax != null) errBand = { min: c.errMin, max: c.errMax };
    const rows = [
      ["频率点", c.freqPoints.join(" / ") + " MHz"],
      ["功率范围", c.pwrMin + " ~ " + c.pwrMax + " dBm，步进 1 dB（整数档）"],
      ["基线偏移 K", (c.powerOffsetDb != null ? c.powerOffsetDb : 0) === 0 ? "0（校准目标 = 档位）"
        : (c.powerOffsetDb > 0 ? "+" : "") + c.powerOffsetDb + " dB（校准目标 = 档位 " + (c.powerOffsetDb > 0 ? "+" : "") + c.powerOffsetDb + "；验证不叠加）"],
      ["误差限", c.errMin + " ~ +" + c.errMax + " dB"],
      ["CW后等待", c.cwSettleMs + " ms"],
      ["标定种子频率", c.seed && c.seed.freqKhz > 0 ? (c.seed.freqKhz / 1000).toFixed(3) + " MHz" : "未保存（用第一频率点）"],
      ["锚点容差", "±" + (c.seedCheckTolDb != null ? c.seedCheckTolDb : 5) + " dB"],
      ["线损补偿", (c.meter.lineLoss >= 0 ? "+" : "") + c.meter.lineLoss + " dB"],
      ["校准验证", (c.calibTest && c.calibTest.enable !== false)
        ? ("开启（误差 [" + c.calibTest.errMin + ", " + c.calibTest.errMax + "] dB" + (c.calibTest.calibAgain ? "，失败点重校准" : "") + "）")
        : "关闭"],
      ["OEM 保存", c.oem.saveEnable ? "开启 @ 0x" + c.oem.baseAddr.toString(16).toUpperCase() : "关闭"]
    ];
    $("ovConfig").innerHTML = rows.map(x =>
      "<div class='kv'><span>" + x[0] + "</span><b>" + x[1] + "</b></div>").join("");
  }

  /* ---------------- 寄存器卡片 ---------------- */
  const REG_CARDS = [
    { key: "scdac", name: "SCDAC GAIN", addr: 0x0C44, bits: "[8:9]" },
    { key: "lpf", name: "LPF GAIN", addr: 0x0C45, bits: "[4:5]" },
    { key: "res", name: "RES ATT", addr: 0x0C46, bits: "[4:7]" },
    { key: "fir", name: "TX_FIR_GAIN", addr: 0x0D44, bits: "[0:6]" }
  ];
  function renderRegCards(values) {
    $("regGrid").innerHTML = REG_CARDS.map(c => {
      const v = values[c.key] >>> 0;
      const desc = regDesc(c.key, v);
      return "<div class='reg-card'>" +
        "<div class='reg-name'>" + c.name + "</div>" +
        "<div class='reg-addr'>" + fmtHex16(c.addr) + "  bit" + c.bits + "</div>" +
        "<div class='reg-value'>" + fmtHex32(v) + "</div>" +
        "<div class='reg-bits'>" + bitFieldText(c.key, v) + "</div>" +
        "<div class='reg-desc" + (desc.indexOf("衰减") >= 0 ? " atten" : "") + "'>" + desc + "</div>" +
        "</div>";
    }).join("");
  }
  function regDesc(key, v) {
    const reg = window.Mock.REGS.find(x => x.key === key);
    if (!reg) return "";
    const code = (v >>> reg.lo) & ((1 << (reg.hi - reg.lo + 1)) - 1);
    const o = reg.options.find(x => x.code === code);
    return o ? o.desc : "--";
  }
  function bitFieldText(key, v) {
    const reg = window.Mock.REGS.find(x => x.key === key);
    if (!reg) return "";
    const code = (v >>> reg.lo) & ((1 << (reg.hi - reg.lo + 1)) - 1);
    return "bit[" + reg.hi + ":" + reg.lo + "] = " + ("0" + code.toString(2)).slice(-(reg.hi - reg.lo + 1));
  }

  /* ---------------- 频率点列表 ---------------- */
  async function renderFreqList() {
    const r = await Api.get("/api/config");
    if (!r.ok) return;
    const c = r.data;
    const list = $("freqList");
    list.innerHTML = "";
    c.freqPoints.forEach(f => {
      const el = document.createElement("div");
      el.className = "freq-item" + (f === c.freqPoints[0] ? " active" : "");
      el.innerHTML = "<span>" + f + "</span><span class='st'>MHz</span>";
      el.addEventListener("click", () => {
        list.querySelectorAll(".freq-item").forEach(x => x.classList.remove("active"));
        el.classList.add("active");
      });
      list.appendChild(el);
    });
  }

  /* ---------------- 极简模式：主界面 / 校准流 / 键盘快捷键 ---------------- */
  function updateSimpleUI() {
    const on = $("simpleModeToggle").checked;
    if (on) {
      document.querySelectorAll(".tab-page").forEach(p => p.classList.remove("active"));
      $("tab-simple-home").classList.add("active");
      setTimeout(() => $("btnSimpleStart").focus(), 60);
    } else {
      $("tab-simple-home").classList.remove("active");
      switchTab("calib");
    }
  }
  /* ---------------- 设备连接拦截（防呆）----------------
     开始校准 / 开始功率核验前检查连接状态：未连接（或功率核验但功率计未启用）→
     弹窗警告并阻止执行，而不是让请求发到后端吃一条 toast */
  function showConnWarn(head, body) {
    $("connWarnHead").textContent = head;
    $("connWarnBody").textContent = body;
    $("connWarnModal").hidden = false;
  }
  async function ensureConnected(kind) {
    let s = null;
    try { const r = await Api.get("/api/status"); if (r.ok) s = r.data; } catch (e) { /* ignore */ }
    const what = kind === "calibtest" ? "功率核验" : "校准";
    if (s && s.deviceConnected) {
      if (kind === "calibtest" && s.meterEnabled === false) {
        showConnWarn("⚠ 无法开始功率核验",
          "功率计未启用（ini [Meter] Enable=0）。功率核验需要测量输出功率，请先在「配置 → 功率计」中勾选启用，保存后重启程序。");
        return false;
      }
      return true;
    }
    let why;
    if (!s) why = "无法获取设备状态，请稍后重试。";
    else {
      const missing = [];
      if (!s.readerConnected) missing.push("UHF 读写器（" + (s.readerCom || "串口未配置") + "）");
      if (s.meterEnabled !== false && !s.meterConnected) missing.push("功率计/频谱仪");
      why = "尚未连接: " + (missing.join("、") || "设备") +
        "。\n请先在「概览」页完成「测试读写器 / 测试功率计」或点击顶栏「连接设备」，两盏指示灯变绿后再开始" + what + "。";
    }
    showConnWarn("⚠ 无法开始" + what, why);
    return false;
  }

  function startCalibFlow() {
    trendData = [];
    calibDoneShown = false;
    window.__calibAwaitStart = true;   // 启动竞态抑制：后端确认 running 前忽略上一轮遗留的完成态，防止旧报告弹窗误弹
    window.__calibPrevRunId = window.__calibLastRunId || null;  // 上一轮 runId：区分「遗留完成态」与「本轮快速结束」
    $("calibSummary").hidden = true;
    // 防呆：未连接设备 → 弹窗警告，不发起启动请求
    ensureConnected("calib").then(ok => {
      if (!ok) { window.__calibAwaitStart = false; return; }
      Api.post("/api/calibration/start").then(r => {
        if (!r.ok) {
          // 启动被后端拒绝（验证或遍历运行中/功率计未启用等）：
          // 不能停留在运行页假装校准中——极简模式退回主界面，完整模式复位按钮
          const msg = r.error || "未知原因";
          toast("校准启动失败: " + msg, "err");
          if ($("simpleModeToggle").checked && $("tab-simple-run").classList.contains("active")) returnSimpleHome();
          else setCalibButtons(false, false);
          $("statusText").textContent = "校准启动失败: " + msg;
          $("statusDot").className = "status-dot err";
          return;
        }
        toast("校准已启动", "ok");
        setCalibButtons(true, false);
        $("statusText").textContent = "校准运行中…";
        $("statusDot").className = "status-dot run";
      });
    });
  }
  function startSimpleCalib() {
    // 防呆：未连接设备 → 弹窗警告，且不切换到运行页（等连接后再开始）
    ensureConnected("calib").then(ok => {
      if (!ok) return;
      document.querySelectorAll(".tab-page").forEach(p => p.classList.remove("active"));
      $("tab-simple-home").classList.remove("active");
      $("tab-simple-run").classList.add("active");
      srReset();
      startCalibFlow();
      setTimeout(() => Charts.resizeAll(), 80);
    });
  }
  function returnSimpleHome() {
    document.querySelectorAll(".tab-page").forEach(p => p.classList.remove("active"));
    $("tab-simple-home").classList.add("active");
    setCalibButtons(false, false);
    setTimeout(() => $("btnSimpleStart").focus(), 60);
  }
  function exitSimpleForReport() {
    $("simpleModeToggle").checked = false;
    document.body.classList.remove("simple-mode");
    $("tab-simple-home").classList.remove("active");
    switchTab("report");
  }
  function stopAndHome() {
    Api.post("/api/calibration/abort").then(() => {
      returnSimpleHome();
      toast("校准流程已停止", "warn");
      $("statusText").textContent = "已停止";
      $("statusDot").className = "status-dot err";
    });
  }
  /* ---------------- 极简模式运行页（专用布局）----------------
     进度条在目标功率上方；双计时（总耗时/当前点耗时）；底部默认折叠日志（步骤+协议帧双页签，可导出）；
     完成弹窗大号 PASS/FAIL + 按流程自适应曲线。寄存器/单步/频率列表等一律不展示，流程完全由 ini 驱动。 */
  const srState = {
    running: false, startTs: 0, pointStartTs: 0, lastPointKey: "",
    stepLog: [],           // [{t, text, cls}] 本次流程累计（后端仅保留最近 60 条，前端滚动累积供导出）
    seenTop: null,         // 上次轮询的最新一条步骤文本（增量识别用）
    protoCount: 0, logOpen: false,
    ctPrev: null,          // 上一轮询的验证状态（running→done 沿触发结果弹窗）
    shown: false,          // 结果弹窗已展示（防重复）
    endWatchTs: null       // 结束看门狗起点：流程停住且未弹窗时计时，超时兜底弹窗防卡死
  };
  const srFmt = ms => {
    if (!isFinite(ms) || ms < 0) ms = 0;
    const sec = Math.floor(ms / 1000);
    const h = Math.floor(sec / 3600), m = Math.floor((sec % 3600) / 60), ss = sec % 60;
    return (h > 0 ? h + ":" : "") + String(m).padStart(2, "0") + ":" + String(ss).padStart(2, "0");
  };
  function srReset() {
    srState.running = true; srState.startTs = Date.now(); srState.pointStartTs = Date.now();
    srState.lastPointKey = ""; srState.stepLog = []; srState.seenTop = null; srState.protoCount = 0;
    $("srTimerTotal").textContent = "00:00";
    $("srTimerPoint").textContent = "00:00";
    $("srProgressFill").style.width = "0%";
    $("srProgressText").textContent = "校准启动中…";
    $("srTarget").textContent = "--"; $("srMeasured").textContent = "--";
    $("srError").textContent = "--"; $("srError").style.color = "";
    $("srFreq").textContent = "--";
    $("srLogStep").innerHTML = "<div class='dim' style='padding:8px 12px'>暂无步骤日志</div>";
    $("srLogProto").innerHTML = "<div class='dim' style='padding:8px 12px'>暂无协议帧</div>";
    srState.ctPrev = null; srState.shown = false; srState.endWatchTs = null;
  }
  function srStopTimers() { srState.running = false; }

  async function pollSimpleRun() {
    if (!$("simpleModeToggle").checked) return;
    if (!$("tab-simple-run").classList.contains("active")) return;
    const r = await Api.get("/api/calibration/progress");
    if (!r.ok) return;
    const p = r.data;
    // 读数
    if (p.target != null) $("srTarget").textContent = (+p.target).toFixed(1);
    if (p.measured != null) $("srMeasured").textContent = (+p.measured).toFixed(2);
    if (p.target != null && p.measured != null) {
      const e = p.measured - p.target;
      $("srError").textContent = (e >= 0 ? "+" : "") + e.toFixed(2);
      $("srError").style.color = inBand(e) ? "var(--ok)" : "var(--fail)";
    }
    $("srFreq").textContent = (p.freq || "--") + " MHz";
    // 进度（校准/验证阶段自动区分文案）；始终拉取验证状态用于完成沿检测
    let ct = null;
    {
      const rc = await Api.get("/api/calibtest/status");
      if (rc.ok && rc.data) ct = rc.data;
    }
    // 验证完成沿：极简模式下校准进度先到 100% 时 pollCalib 的完成分支已被消费，
    // 此处兜底在验证 running→done 时弹出结果弹窗（只弹一次）
    if (srState.ctPrev && srState.ctPrev.running && ct && !ct.running && ct.done && !srState.shown) {
      srState.shown = true;
      srShowComplete();
    }
    srState.ctPrev = ct;
    // 结束看门狗：流程已停（自动验证期间 running 保持 true，到这里即全流程结束/异常终止）却未弹窗——
    // 覆盖任何后端收尾遗漏路径。5 秒兜底弹出结果窗，运行页绝不永久停在「流程结束」。
    // 启动窗口（awaitStart 且 totalPoints>0）不计时：锚点测量可能数秒后才置 running，避免误弹。
    if (!p.running && !srState.shown && (!window.__calibAwaitStart || !p.totalPoints)) {
      if (srState.endWatchTs == null) srState.endWatchTs = Date.now();
      if (Date.now() - srState.endWatchTs > 5000) srShowComplete(p.error || "");
    } else {
      srState.endWatchTs = null;
    }
    $("srProgressFill").style.width = p.progress + "%";
    if (!p.running) {
      $("srProgressText").textContent = p.totalPoints ? "流程结束" : "未开始";
    } else if (p.paused) {
      $("srProgressText").textContent = "已暂停 · 第 " + p.currentPoint + "/" + p.totalPoints + " 点（" + p.progress + "%）";
    } else if (p.calibTestRunning && ct) {
      $("srProgressText").textContent = "功率审查中 · 第 " + ct.round + "/" + ct.totalRounds + " 轮（已测 " + (ct.points || []).length + " 点）";
    } else {
      $("srProgressText").textContent = "校准中 · 第 " + p.currentPoint + "/" + p.totalPoints + " 点（" + p.progress + "%）";
    }
    // 当前点计时：校准按点号+目标，验证按轮次+已测点数
    const key = p.calibTestRunning && ct
      ? "v" + ct.round + "#" + (ct.points || []).length
      : "c" + p.currentPoint + "@" + (p.target != null ? p.target : "-");
    if (key !== srState.lastPointKey) { srState.lastPointKey = key; srState.pointStartTs = Date.now(); }
    // 步骤日志增量累积（后端 steps 最新在前，保留 60 条）
    const steps = p.steps || [];
    if (steps.length) {
      if (srState.seenTop === null) {
        steps.slice().reverse().forEach(x => srState.stepLog.push({ t: new Date(), text: x.text, cls: x.cls || "" }));
      } else if (steps[0].text !== srState.seenTop) {
        let i = steps.findIndex(x => x.text === srState.seenTop);
        const news = (i > 0 ? steps.slice(0, i) : steps).slice().reverse();
        news.forEach(x => srState.stepLog.push({ t: new Date(), text: x.text, cls: x.cls || "" }));
      }
      srState.seenTop = steps[0].text;
      const pane = $("srLogStep");
      pane.innerHTML = srState.stepLog.slice(-400).map(x =>
        "<div class='sr-log-line " + (x.cls || "run") + "'>" + esc(x.text) + "</div>").join("");
      const body = $("srLogBody");
      if (srState.logOpen && body.scrollHeight - body.scrollTop - body.clientHeight < 60) body.scrollTop = body.scrollHeight;
    }
    // 协议帧页签（低频刷新）
    if (++srState.protoCount % 4 === 0) {
      const rl = await Api.get("/api/logs?channel=all&dir=all&q=");
      if (rl.ok && rl.data) {
        const rows = (rl.data.logs || []).slice(0, 200);
        $("srLogProto").innerHTML = rows.length ? rows.map(l => {
          const ch = l.channel === "reader" ? "读写器" : l.channel === "meter" ? "功率计" : "系统";
          return "<div class='sr-log-line run'><span class='dim'>" + l.time + " [" + ch + "]" +
            (l.dir === "tx" ? " TX→ " : l.dir === "rx" ? " ←RX " : " ") + "</span>" + esc(l.hex || "") +
            " <span class='dim'>" + esc(l.desc || "") + "</span></div>";
        }).join("") : "<div class='dim' style='padding:8px 12px'>暂无协议帧</div>";
      }
    }
  }

  function srTick() {
    if (!srState.running) return;
    const now = Date.now();
    $("srTimerTotal").textContent = srFmt(now - srState.startTs);
    $("srTimerPoint").textContent = srFmt(now - srState.pointStartTs);
  }

  /* 极简完成弹窗：大号 PASS/FAIL + 按流程自适应曲线（验证→目标vs实测+误差带；无验证→误差柱状图）。
     errMsg 非空 = 流程异常终止；报告获取失败/为空（如锚点失败无校准点）时降级弹窗给出结论与出路，
     绝不能只 toast 后静默返回——运行页会永久停在「流程结束」且无任何操作入口（卡死） */
  function srShowComplete(errMsg) {
    if (srState.shown) return;   // 验证完成沿与校准完成分支可能双触发
    srState.shown = true;
    srStopTimers();
    const totalStr = srFmt(Date.now() - srState.startTs);
    Api.get("/api/report").then(r => {
      if (!r.ok || !r.data) {
        const v = $("srVerdict");
        v.textContent = "✕ 未完成";
        v.className = "sr-verdict fail";
        $("srSub").textContent = errMsg ? ("流程异常终止: " + errMsg) : "报告数据不可用（流程可能异常终止，详情见运行日志）";
        $("srStats").innerHTML = "<span>总耗时 <b>" + totalStr + "</b></span>" +
          "<span>可导出「步骤日志 / 协议日志」供分析</span>";
        $("srChart").innerHTML = "";
        $("srResultModal").hidden = false;
        return;
      }
      const rep = r.data;
      const isCt = rep.reportMode === "calibtest";
      const v = $("srVerdict");
      v.textContent = rep.verdict === "PASS" ? "PASS ✓" : "FAIL ✗";
      v.className = "sr-verdict " + (rep.verdict === "PASS" ? "pass" : "fail");
      $("srSub").textContent = errMsg
        ? ("流程异常终止: " + errMsg)
        : isCt
          ? "功率审查结论 · 校准验证最终轮（误差窗口 [" + rep.calibTest.errMin + ", " + rep.calibTest.errMax + "] dB）"
          : "校准结果结论（未执行功率审查）";
      const st = [
        "<span>通过 <b style='color:var(--ok)'>" + rep.pass + "</b> / " + rep.total + " 点</span>",
        "<span>失败 <b style='color:var(--fail)'>" + rep.fail + "</b> 点</span>",
        "<span>平均误差 <b>" + (rep.avg >= 0 ? "+" : "") + rep.avg + "</b> dB</span>",
        "<span>最大误差 <b>+" + rep.max + "</b> dB</span>",
        "<span>总耗时 <b>" + totalStr + "</b></span>"
      ];
      if (rep.over.length) st.push("<span>超差点 <b style='color:var(--fail)'>" + rep.over.length + "</b></span>");
      $("srStats").innerHTML = st.join("");
      $("srResultModal").hidden = false;
      setTimeout(() => srRenderChart(rep), 60);
    });
  }

  function srRenderChart(rep) {
    const el = $("srChart");
    let chart = echarts.getInstanceByDom(el);
    if (chart) chart.dispose();
    chart = echarts.init(el);
    const dark = document.body.dataset.theme === "dark";
    const t = dark
      ? { text: "#8ea0b5", line: "#2a3542", grid: "#1c2630", accent: "#4cc2ff", ok: "#2ea043", fail: "#f85149", ideal: "#d29922" }
      : { text: "#5b6b7b", line: "#dde4ea", grid: "#eef2f6", accent: "#0f7fd6", ok: "#1a7f37", fail: "#cf222e", ideal: "#b8860b" };
    const pts = rep.points.filter(p => p.target != null && p.measured != null);
    if (rep.reportMode === "calibtest") {
      // 功率审查：目标 vs 实测 + y=x 对角线 + 误差带
      const lo = pts.length ? Math.min.apply(null, pts.map(p => Math.min(p.target, p.measured))) - 2 : 0;
      const hi = pts.length ? Math.max.apply(null, pts.map(p => Math.max(p.target, p.measured))) + 2 : 40;
      const emin = rep.calibTest.errMin, emax = rep.calibTest.errMax;
      chart.setOption({
        animation: false,
        grid: { left: 56, right: 24, top: 34, bottom: 40 },
        tooltip: { trigger: "item", formatter: p => {
          const a = p.data;
          if (a && a.length === 2 && p.seriesName === "实测功率") {
            const e = a[1] - a[0];
            return "目标 " + a[0].toFixed(1) + " dBm<br/>实测 " + a[1].toFixed(2) + " dBm<br/>误差 <b>" + (e >= 0 ? "+" : "") + e.toFixed(2) + " dB</b>";
          }
          return p.seriesName;
        } },
        legend: { top: 4, textStyle: { color: t.text, fontSize: 11 }, data: ["实测功率", "目标功率(y=x)", "误差带"] },
        xAxis: { type: "value", name: "目标功率 (dBm)", min: lo, max: hi, axisLine: { lineStyle: { color: t.line } }, axisLabel: { color: t.text }, splitLine: { lineStyle: { color: t.grid } } },
        yAxis: { type: "value", name: "实测功率 (dBm)", min: lo, max: hi, axisLine: { lineStyle: { color: t.line } }, axisLabel: { color: t.text }, splitLine: { lineStyle: { color: t.grid } } },
        series: [
          { name: "目标功率(y=x)", type: "line", data: [[lo, lo], [hi, hi]], symbol: "none", lineStyle: { color: t.ideal, type: "dashed", width: 1 }, itemStyle: { color: t.ideal } },
          { name: "误差带", type: "line", data: [[lo, lo + emin], [hi, hi + emin]], symbol: "none", lineStyle: { color: t.grid, width: 1, type: "dotted" }, itemStyle: { color: t.grid } },
          { name: "误差带", type: "line", data: [[lo, lo + emax], [hi, hi + emax]], symbol: "none", lineStyle: { color: t.grid, width: 1, type: "dotted" }, itemStyle: { color: t.grid } },
          { name: "实测功率", type: "line", data: pts.map(p => [p.target, p.measured]), symbol: "circle", symbolSize: 8,
            lineStyle: { color: t.accent, width: 2 }, itemStyle: { color: t.accent, borderColor: "#fff", borderWidth: 1 } },
          { name: "失败点", type: "scatter", data: pts.filter(p => !p.pass).map(p => [p.target, p.measured]), symbol: "circle", symbolSize: 13, itemStyle: { color: t.fail, borderColor: "#fff", borderWidth: 1 } }
        ]
      }, true);
    } else {
      // 校准结果：每点误差柱状图（通过绿/失败红）+ 误差带
      chart.setOption({
        animation: false,
        grid: { left: 56, right: 24, top: 34, bottom: 40 },
        tooltip: { trigger: "item", formatter: p => {
          const pt = pts[p.dataIndex];
          return pt ? "<b>" + pt.freq + " MHz @ " + pt.target + " dBm</b><br/>实测 " + pt.measured + " dBm · 误差 " + (pt.err >= 0 ? "+" : "") + pt.err + " dB" + (pt.pass ? " ✓" : " ✗") : "";
        } },
        legend: { top: 4, textStyle: { color: t.text, fontSize: 11 }, data: ["误差"] },
        xAxis: { type: "category", data: pts.map(p => String(p.target)), name: "目标功率 (dBm)", axisLine: { lineStyle: { color: t.line } }, axisLabel: { color: t.text } },
        yAxis: { type: "value", name: "误差 (dB)", axisLine: { lineStyle: { color: t.line } }, axisLabel: { color: t.text }, splitLine: { lineStyle: { color: t.grid } } },
        series: [
          { name: "误差", type: "bar", barWidth: "62%", data: pts.map(p => ({ value: p.err, itemStyle: { color: p.pass ? t.ok : t.fail, borderRadius: [3, 3, 0, 0] } })) },
          { name: "误差上限", type: "line", data: pts.map(() => errBand.max), symbol: "none", lineStyle: { color: t.fail, type: "dashed", width: 1 }, itemStyle: { color: t.fail } },
          { name: "误差下限", type: "line", data: pts.map(() => errBand.min), symbol: "none", lineStyle: { color: t.fail, type: "dashed", width: 1 }, itemStyle: { color: t.fail } }
        ]
      }, true);
    }
  }

  /* 折叠日志交互 + 导出 */
  function initSimpleRunUI() {
    $("btnSrStop").addEventListener("click", stopAndHome);
    $("srLogHead").addEventListener("click", e => {
      if (e.target.closest("button")) return;   // 按钮/页签不触发折叠
      srState.logOpen = !srState.logOpen;
      $("srLog").classList.toggle("open", srState.logOpen);
    });
    document.querySelectorAll(".sr-log-tab").forEach(b => b.addEventListener("click", () => {
      document.querySelectorAll(".sr-log-tab").forEach(x => x.classList.toggle("active", x === b));
      $("srLogStep").classList.toggle("active", b.dataset.lt === "step");
      $("srLogProto").classList.toggle("active", b.dataset.lt === "proto");
    }));
    $("btnSrExportStep").addEventListener("click", () => {
      if (!srState.stepLog.length) { toast("暂无步骤日志可导出", "warn"); return; }
      const lines = srState.stepLog.map(x =>
        x.t.toTimeString().slice(0, 8) + "  [" + (x.cls || "run") + "]  " + x.text);
      const d = new Date();
      const tag = d.getFullYear() + String(d.getMonth() + 1).padStart(2, "0") + String(d.getDate()).padStart(2, "0") + "-" + d.toTimeString().slice(0, 8).replace(/:/g, "");
      Api.download("FM13RD1618_StepsLog_" + tag + ".txt", "\uFEFF" + lines.join("\r\n"), "text/plain;charset=utf-8");
      toast("步骤日志已导出（" + lines.length + " 条）", "ok");
    });
    $("btnSrExportProto").addEventListener("click", async () => {
      const r = await Api.get("/api/logs?channel=all&dir=all&q=");
      if (!r.ok || !r.data || !(r.data.logs || []).length) { toast("暂无协议日志可导出", "warn"); return; }
      const lines = (r.data.logs || []).slice().reverse().map(l =>
        l.time + "  [" + (l.channel === "reader" ? "读写器" : l.channel === "meter" ? "功率计" : "系统") + "]" +
        (l.dir === "tx" ? " TX→ " : l.dir === "rx" ? " ←RX " : " ") + (l.hex || "") + "  " + (l.desc || ""));
      const d = new Date();
      const tag = d.getFullYear() + String(d.getMonth() + 1).padStart(2, "0") + String(d.getDate()).padStart(2, "0") + "-" + d.toTimeString().slice(0, 8).replace(/:/g, "");
      Api.download("FM13RD1618_ProtoLog_" + tag + ".txt", "\uFEFF" + lines.join("\r\n"), "text/plain;charset=utf-8");
      toast("协议日志已导出（" + lines.length + " 条）", "ok");
    });
    // 弹窗按钮
    $("btnSrModalHome").addEventListener("click", () => { $("srResultModal").hidden = true; returnSimpleHome(); });
    $("btnSrModalAgain").addEventListener("click", () => { $("srResultModal").hidden = true; startSimpleCalib(); });
    $("btnSrModalReport").addEventListener("click", () => { $("srResultModal").hidden = true; exitSimpleForReport(); });
    setInterval(srTick, 1000);
    setInterval(pollSimpleRun, 500);
  }

  function initSimpleMode() {
    $("btnSimpleStart").addEventListener("click", startSimpleCalib);
    document.addEventListener("keydown", e => {
      if (!$("simpleModeToggle").checked) return;
      // 未连接警告弹窗：空格/ESC 关闭（不触发开始）
      if (!$("connWarnModal").hidden) {
        if (e.code === "Space" || e.code === "Escape" || e.key === "Enter") { e.preventDefault(); $("connWarnModal").hidden = true; }
        return;
      }
      // 极简结果弹窗：空格=回主界面 / F5=重新校准 / F12=查看报告 / ESC=关闭
      if (!$("srResultModal").hidden) {
        if (e.code === "Space") { e.preventDefault(); $("srResultModal").hidden = true; returnSimpleHome(); }
        else if (e.key === "F5") { e.preventDefault(); $("srResultModal").hidden = true; startSimpleCalib(); }
        else if (e.key === "F12") { e.preventDefault(); $("srResultModal").hidden = true; exitSimpleForReport(); }
        else if (e.code === "Escape") { e.preventDefault(); $("srResultModal").hidden = true; }
        return;
      }
      // 完成弹窗：空格=确认回主界面 / F5=重新校准 / ESC=停止 / F12=查看报告
      if (!$("calibModal").hidden) {
        if (e.code === "Space") { e.preventDefault(); $("calibModal").hidden = true; returnSimpleHome(); }
        else if (e.key === "F5") { e.preventDefault(); $("calibModal").hidden = true; startSimpleCalib(); }
        else if (e.code === "Escape") { e.preventDefault(); $("calibModal").hidden = true; stopAndHome(); }
        else if (e.key === "F12") { e.preventDefault(); $("calibModal").hidden = true; exitSimpleForReport(); }
        return;
      }
      // 主界面：空格/回车 开始校准
      if ($("tab-simple-home").classList.contains("active") && (e.code === "Space" || e.key === "Enter")) {
        e.preventDefault();
        startSimpleCalib();
      }
      // 运行页：ESC 停止校准回主界面
      if ($("tab-simple-run").classList.contains("active") && e.code === "Escape") {
        e.preventDefault();
        stopAndHome();
      }
    });
  }

  /* ---------------- OEM 校准数据读取 / 修改 / 回写 ---------------- */
  async function readOemData() {
    const r = await Api.get("/api/oem/caldata");
    if (!r.ok) { toast("读取失败: " + r.error, "err"); return; }
    const d = r.data;
    const tbody = $("oemTable").querySelector("tbody");
    tbody.innerHTML = d.entries.map(e => {
      const addr = "0x" + (d.baseAddr + e.dbm * d.addrStep).toString(16).toUpperCase().padStart(4, "0");
      return "<tr><td>" + e.dbm + "</td><td class='dim'>" + addr + "</td>" +
        "<td><input class='oem-input' data-dbm='" + e.dbm + "' data-f='reg44' data-orig='" + fmtHex32(e.reg44) + "' value='" + fmtHex32(e.reg44) + "' spellcheck='false'></td>" +
        "<td><input class='oem-input' data-dbm='" + e.dbm + "' data-f='fir' data-orig='" + fmtHex32(e.fir) + "' value='" + fmtHex32(e.fir) + "' spellcheck='false'></td>" +
        "<td><input class='oem-input' data-dbm='" + e.dbm + "' data-f='reg46' data-orig='" + fmtHex32(e.reg46) + "' value='" + fmtHex32(e.reg46) + "' spellcheck='false'></td>" +
        "<td><input class='oem-input' data-dbm='" + e.dbm + "' data-f='reg45' data-orig='" + fmtHex32(e.reg45) + "' value='" + fmtHex32(e.reg45) + "' spellcheck='false'></td></tr>";
    }).join("");
    // 修改提醒：与读取值不一致的输入框标红
    $("oemTable").addEventListener("input", e => {
      if (!e.target.classList || !e.target.classList.contains("oem-input")) return;
      const orig = e.target.dataset.orig;
      if (orig !== undefined && e.target.value.trim().toLowerCase() !== orig.toLowerCase()) {
        e.target.classList.add("oem-dirty");
      } else {
        e.target.classList.remove("oem-dirty");
      }
    });
    toast("已读取 " + d.entries.length + " 档 OEM 校准数据，可修改后回写", "ok");
  }
  async function writeOemData() {
    const inputs = document.querySelectorAll("#oemTable .oem-input");
    if (!inputs.length) { toast("请先读取 OEM 数据", "warn"); return; }
    const map = {};
    let bad = false;
    inputs.forEach(inp => {
      const v = parseInt(inp.value.trim(), 16);
      if (isNaN(v) || v < 0 || v > 0xFFFFFFFF) { bad = true; return; }
      const key = +inp.dataset.dbm;
      if (!map[key]) map[key] = { dbm: key };
      map[key][inp.dataset.f] = v;
    });
    if (bad) { toast("存在非法十六进制值，请检查", "err"); return; }
    const entries = Object.keys(map).map(k => map[k]);
    const r = await Api.post("/api/oem/caldata", { entries: entries });
    if (!r.ok) { toast(r.error || "OEM 回写被拒绝", "err"); return; }
    // 回写成功：清除标红并同步原始值
    document.querySelectorAll("#oemTable .oem-input").forEach(inp => {
      inp.dataset.orig = inp.value.trim();
      inp.classList.remove("oem-dirty");
    });
    toast("OEM 校准数据已回写（" + entries.length + " 档）", "ok");
    refreshLogs(true);
  }

  /* ---------------- 校准控制 ---------------- */
  function initCalibControls() {
    $("btnStartCalib").addEventListener("click", startCalibFlow);
    $("btnPauseCalib").addEventListener("click", async () => {
      const running = $("btnPauseCalib").dataset.mode !== "resume";
      if (running) {
        await Api.post("/api/calibration/pause");
        $("btnPauseCalib").textContent = "▶ 继续";
        $("btnPauseCalib").dataset.mode = "resume";
        $("btnPauseCalib").classList.add("primary");
      } else {
        await Api.post("/api/calibration/resume");
        $("btnPauseCalib").textContent = "⏸ 暂停";
        $("btnPauseCalib").dataset.mode = "pause";
        $("btnPauseCalib").classList.remove("primary");
      }
    });
    $("btnAbortCalib").addEventListener("click", async () => {
      await Api.post("/api/calibration/abort");
      toast("校准已中止", "warn");
      setCalibButtons(false, false);
      $("statusText").textContent = "校准已中止";
      $("statusDot").className = "status-dot err";
    });

    // 单步校准控制
    $("btnStepStart").addEventListener("click", async () => {
      const r = await Api.post("/api/calibration/step/start");
      if (!r.ok) { toast("单步启动失败: " + r.error, "err"); return; }
      if (r.data && r.data.started === false) { toast(r.data.error || "单步校准已在运行或无校准点", "warn"); return; }
      toast("单步校准已就绪，点击「单步执行」逐步推进", "ok");
      stepDoneShown = false;
      if (stepPollTimer) clearInterval(stepPollTimer);
      stepPollTimer = setInterval(pollStepStatus, 500);
      refreshStepStatus();
    });
    $("btnStepNext").addEventListener("click", async () => {
      const btn = $("btnStepNext");
      btn.disabled = true;
      try {
        const r = await Api.post("/api/calibration/step/next");
        if (!r.ok) { toast("单步执行失败: " + r.error, "err"); return; }
        if (r.data && r.data.ok === false) { toast(r.data.error || "无法执行", "warn"); return; }
        applyStepStatus(r.data);
      } finally {
        btn.disabled = false;
      }
    });
    $("btnStepReset").addEventListener("click", async () => {
      await Api.post("/api/calibration/step/reset");
      toast("单步校准已重置", "warn");
      if (stepPollTimer) { clearInterval(stepPollTimer); stepPollTimer = null; }
      $("stepPhaseBar").hidden = true;
      $("btnStepNext").disabled = true;
      $("btnStepReset").disabled = true;
      $("btnStepStart").disabled = false;
    });
  }

  let stepPollTimer = null;
  let stepDoneShown = false;

  // 应用单步状态到 UI
  function applyStepStatus(d) {
    if (!d) return;
    const bar = $("stepPhaseBar");
    bar.hidden = false;
    $("stepPhaseText").textContent = "第 " + (d.currentPoint || 0) + "/" + (d.totalPoints || 0) + " 点 · " + (d.phase || "--");
    $("stepNextAction").textContent = d.nextAction ? "下一步: " + d.nextAction : "--";
    // 步骤日志（复用 stepList）
    if (Array.isArray(d.steps) && d.steps.length) {
      $("stepList").innerHTML = d.steps.map(s =>
        "<div class='step-item " + (s.cls || "") + "'>" + esc(s.text) + "</div>").join("");
    }
    // 寄存器卡片
    if (d.regs) renderRegCards(d.regs);
    // 读数
    if (d.target != null) $("readTarget").textContent = (+d.target).toFixed(2);
    if (d.measured != null) $("readMeasured").textContent = (+d.measured).toFixed(2);
    if (d.target != null && d.measured != null) {
      const e = (+d.measured) - (+d.target);
      $("readError").textContent = (e >= 0 ? "+" : "") + e.toFixed(2);
      $("readError").style.color = inBand(e) ? "var(--ok)" : "var(--fail)";
    }
    $("readFreq").textContent = (d.freq || "--") + " MHz";
    // 按钮状态
    const active = d.active;
    const done = d.done;
    $("btnStepStart").disabled = active;
    $("btnStepNext").disabled = !active;
    $("btnStepReset").disabled = !active && !done;
    if (done) {
      $("btnStepStart").disabled = false;
      if (!stepDoneShown) {
        stepDoneShown = true;
        if (stepPollTimer) { clearInterval(stepPollTimer); stepPollTimer = null; }
        toast("单步校准完成", "ok");
        if (d.moduleReset) setTimeout(() => toast("模组已复位（校准结果已固化到 OEM）", "warn"), 400);
        refreshReport();
      }
    }
  }

  async function refreshStepStatus() {
    const r = await Api.get("/api/calibration/step/status");
    if (r.ok && r.data) applyStepStatus(r.data);
  }

  async function pollStepStatus() {
    const r = await Api.get("/api/calibration/step/status");
    if (!r.ok || !r.data) return;
    applyStepStatus(r.data);
  }
  function setCalibButtons(running, paused) {
    $("btnStartCalib").disabled = running;
    $("btnPauseCalib").disabled = !running;
    $("btnAbortCalib").disabled = !running;
    $("btnPauseCalib").textContent = "⏸ 暂停";
    $("btnPauseCalib").dataset.mode = "pause";
    $("btnPauseCalib").classList.remove("primary");
    void paused;
  }

  /* 校准参考表信息栏：表驱动校准的选档来源，锚定后显示 Δ 偏移与形状告警 */
  function renderTableInfo(t) {
    const el = $("calibTableInfo");
    if (!el) return;
    if (!t) { el.textContent = "参考表：未加载（校准将走继承递进 + 实测搜索）"; el.className = "hint"; return; }
    const bits = ["参考表：" + (t.file || "-") + "（" + (t.points || 0) + " 点" +
      (t.fileTime ? "，" + t.fileTime : "") + (t.apertureRows ? "，孔径内 " + t.apertureRows + " 行" : "") + "）"];
    if (t.anchored && t.dLow != null)
      bits.push("锚定 Δ低 " + (t.dLow >= 0 ? "+" : "") + t.dLow + " / Δ高 " + (t.dHigh >= 0 ? "+" : "") + t.dHigh + " dB" +
        (t.freqMatch === false ? "（表非本频点数据）" : "") + (t.shapeWarn ? " ⚠ 形状偏差告警" : ""));
    if (t.rtComp != null && Math.abs(t.rtComp) >= 0.05)
      bits.push("实时补偿 " + (t.rtComp >= 0 ? "+" : "") + t.rtComp + " dB（校准中按实测残差滚动修正，加速下一点查表逼近）");
    if (!t.anchored && t.note) bits.push(t.note);
    el.textContent = bits.join("；");
    el.className = "hint" + (t.shapeWarn || t.note ? " warn" : "");
  }

  let trendData = [];
  let calibDoneShown = false;
  async function pollCalib() {
    const r = await Api.get("/api/calibration/progress");
    if (!r.ok) return;
    const p = r.data;
    $("calibProgressFill").style.width = p.progress + "%";
    $("calibProgressText").textContent = p.running
      ? (p.paused ? "已暂停 · " : "") + "第 " + p.currentPoint + "/" + p.totalPoints + " 点（" + p.progress + "%）"
      : (p.totalPoints ? "完成 " + p.totalPoints + " 点" : "未开始");
    renderTableInfo(p.tableInfo);
    if (p.target != null) $("readTarget").textContent = p.target.toFixed(2);
    if (p.measured != null) $("readMeasured").textContent = p.measured.toFixed(2);
    if (p.target != null && p.measured != null) {
      const e = p.measured - p.target;
      $("readError").textContent = (e >= 0 ? "+" : "") + e.toFixed(2);
      $("readError").style.color = inBand(e) ? "var(--ok)" : "var(--fail)";
    }
    $("readFreq").textContent = (p.freq || "--") + " MHz";
    $("cwDot").className = "cw-dot " + (p.cwOn ? "on" : "");
    renderRegCards(p.regs || {});

    // 步骤列表
    $("stepList").innerHTML = (p.steps || []).map(s =>
      "<div class='step-item " + s.cls + "'>" + esc(s.text) + "</div>").join("");

    // 实时曲线累积
    if (p.target != null && p.measured != null && p.running) {
      const last = trendData[trendData.length - 1];
      if (!last || Math.abs(last.target - p.target) > 1e-9 || Math.abs(last.measured - p.measured) > 1e-9) {
        trendData.push({ target: p.target, measured: p.measured });
        if (trendData.length > 200) trendData.shift();
        Charts.renderPowerTrend($("chartPowerTrend"), trendData);
      }
    }
    if (p.running) window.__calibAwaitStart = false;   // 后端已进入运行：解除完成分支抑制
    if (p.runId != null) window.__calibLastRunId = p.runId;
    // 完成/终止判定：进度到 100%，或后端给出 error（锚点失败/校准异常——此时进度未满也要弹出结果给出出路）
    if (!p.running && p.totalPoints && (p.progress >= 100 || p.error) && !calibDoneShown) {
      // 竞态窗口甄别：本轮从未观察到 running，且完成态无 runId（旧后端）/无基线（页面刚刷新）/仍是上一轮 runId
      // → 属遗留数据，吞掉；runId 已是本轮（快速失败/异常终止）则照常走完成分支弹窗
      if (window.__calibAwaitStart && (p.runId == null || window.__calibPrevRunId == null || p.runId === window.__calibPrevRunId)) {
        calibDoneShown = true;
      } else {
      calibDoneShown = true;
      $("statusDot").className = p.error ? "status-dot err" : "status-dot ok";
      setCalibButtons(false, false);
      if (p.error) {
        $("statusText").textContent = "校准异常终止: " + p.error;
        toast("校准异常终止: " + p.error, "err");
      }
      // [CalibTest] 验证流程启用时：不弹校准完成弹窗（会盖住验证曲线），改为提示并让验证页展示
      Api.get("/api/calibtest/status").then(r => {
        const ct = (r.ok && r.data) ? r.data : null;
        if (!p.error && ct && ct.enabled && !ct.done && !ct.aborted) {
          $("statusText").textContent = "校准完成，正在进行校准验证…";
          toast("校准完成，已进入校准验证流程", "ok");
          refreshReport();
        } else if ($("simpleModeToggle").checked) {
          $("statusText").textContent = p.error ? "校准异常终止" : "校准流程结束";
          srShowComplete(p.error || "");
        } else {
          $("statusText").textContent = p.error ? "校准异常终止，请查看日志" : "校准完成，请查看总结与报告";
          showCalibComplete(p.error || "");
        }
      });
      if (p.moduleReset) setTimeout(() => toast("模组已复位（校准结果已固化到 OEM）", "warn"), 400);
      refreshLogs(true);
      }
    }
  }

  /* 校准完成：总结面板 + 弹窗（errMsg 非空 = 流程异常终止；报告不可用时降级弹窗给出结论与出路） */
  function showCalibComplete(errMsg) {
    Api.get("/api/report").then(r => {
      if (!r.ok || !r.data) {
        $("calibModalHead").textContent = "✗ 校准未完成";
        $("calibModalBody").innerHTML =
          (errMsg ? "流程异常终止: " + esc(errMsg) : "报告数据不可用（流程可能异常终止）") +
          "<br>详情见「协议日志」与步骤日志；排查后可重新开始校准";
        $("calibModal").hidden = false;
        return;
      }
      const rep = r.data;
      Api.get("/api/calibration/progress").then(rp => {
        if (rp.ok && rp.data) showCalibModal(rep, rp.data.moduleReset);
        else showCalibModal(rep, false);
      });
      refreshReport();
      // 显著总结面板
      const s = $("calibSummary");
      s.hidden = false;
      s.classList.remove("pass", "fail");
      s.classList.add(rep.verdict === "PASS" ? "pass" : "fail");
      const isCt = rep.reportMode === "calibtest";
      $("csVerdict").textContent = rep.verdict;
      $("csTitle").textContent = isCt ? "校准完成 · 功率审查结论（最终轮验证）" : "本次校准完成";
      $("csPass").textContent = rep.pass;
      $("csFail").textContent = rep.fail;
      $("csAvg").textContent = (rep.avg >= 0 ? "+" : "") + rep.avg;
      $("csMax").textContent = "+" + rep.max;
      $("csIssues").innerHTML = rep.over.length
        ? "⚠ " + rep.over.length + " 个功率点超差：" + rep.over.slice(0, 5)
            .map(o => o.freq + "MHz @" + o.target + "dBm（" + (o.err >= 0 ? "+" : "") + o.err + "dB）").join("，") +
          (rep.over.length > 5 ? " …" : "")
        : "✓ 全部功率点均在误差范围内";
    });
  }

  function showCalibModal(rep, moduleReset) {
    const isCt = rep.reportMode === "calibtest";
    const head = isCt ? "校准完成 · 功率审查" : "校准完成";
    $("calibModalHead").textContent = (rep.verdict === "PASS" ? "✓ " : "✗ ") + head + "（" + rep.verdict + "）";
    $("calibModalBody").innerHTML =
      (isCt ? "功率审查（最终轮验证）" : "校准") + "通过 <b>" + rep.pass + "</b> / " + rep.total + " 点，失败 <b>" + rep.fail + "</b> 点<br>" +
      "平均误差 " + (rep.avg >= 0 ? "+" : "") + rep.avg + " dB，最大误差 +" + rep.max + " dB" +
      (moduleReset
        ? "<br>💾 校准结果已固化到 OEM<br>🔄 <b>模组已复位</b>（新功率表已生效）"
        : "") +
      (rep.over.length
        ? "<br>⚠ 存在 " + rep.over.length + " 个超差功率点，详情见报告"
        : "<br>✓ 未发现超差问题");
    $("calibModal").hidden = false;
  }

  function esc(s) { return String(s).replace(/[&<>"']/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c])); }

  /* ---------------- 协议日志 ---------------- */
  let logPaused = false;
  function initLogControls() {
    $("btnLogPause").addEventListener("click", () => {
      logPaused = !logPaused;
      $("btnLogPause").textContent = logPaused ? "▶ 继续" : "⏸ 暂停";
      $("btnLogPause").classList.toggle("primary", logPaused);
    });
    $("btnLogClear").addEventListener("click", async () => {
      await Api.post("/api/logs/clear");
      $("logTable").querySelector("tbody").innerHTML = "";
      $("logStats").textContent = "0 条记录";
    });
    ["logChannel", "logDir", "logSearch"].forEach(id => {
      $(id).addEventListener("input", () => refreshLogs(true));
      $(id).addEventListener("change", () => refreshLogs(true));
    });
  }
  async function refreshLogs(force) {
    if (logPaused && !force) return;
    const q = "?channel=" + encodeURIComponent($("logChannel").value) +
      "&dir=" + encodeURIComponent($("logDir").value) +
      "&q=" + encodeURIComponent($("logSearch").value);
    const r = await Api.get("/api/logs" + q);
    if (!r.ok) return;
    const data = r.data;
    const rows = Array.isArray(data) ? data : (data && data.logs) || [];
    const total = Array.isArray(data) ? rows.length : (data && data.count != null ? data.count : rows.length);
    const tbody = $("logTable").querySelector("tbody");
    tbody.innerHTML = rows.map(l => {
      const chCls = l.channel === "reader" ? "ch-reader" : "ch-meter";
      const chName = l.channel === "reader" ? "读写器" : "功率计";
      const dirCls = l.dir === "tx" ? "dir-tx" : "dir-rx";
      return "<tr>" +
        "<td class='dim'>" + l.id + "</td>" +
        "<td>" + l.time + "</td>" +
        "<td class='" + chCls + "'>" + chName + "</td>" +
        "<td class='" + dirCls + "'>" + (l.dir === "tx" ? "TX →" : "← RX") + "</td>" +
        "<td class='hex'>" + esc(l.hex) + "</td>" +
        "<td class='dim'>" + esc(l.desc || "") + "</td>" +
        "</tr>";
    }).join("");
    $("logStats").textContent = "显示 " + rows.length + " 条记录（共 " + total + " 条）";
    if ($("logAutoScroll").checked && !logPaused) {
      const wrap = $("logTable").closest(".table-wrap");
      wrap.scrollTop = 0;
    }
  }

  /* ---------------- 报告 ---------------- */
  async function refreshReport() {
    const r = await Api.get("/api/report");
    if (!r.ok || !r.data) return;
    const rep = r.data;
    const v = $("reportVerdict").querySelector(".verdict-value");
    v.textContent = rep.verdict;
    v.className = "verdict-value " + (rep.verdict === "PASS" ? "pass" : "fail");
    // 报告模式：校准验证（功率审查）正常完成 → 报告主体为最终轮验证结果；否则为校准结果
    const isCt = rep.reportMode === "calibtest";
    const mode = $("reportMode");
    if (mode) {
      mode.textContent = isCt
        ? "功率审查报告 · 校准验证最终轮（误差窗口 [" + rep.calibTest.errMin + ", " + rep.calibTest.errMax + "] dB）"
        : "校准结果报告（未执行功率审查）";
      mode.className = "verdict-mode " + (isCt ? "ct" : "calib");
    }
    // 校准验证结论见「校准验证」页签（[CalibTest]）
    $("stTotal").textContent = rep.total;
    $("stPass").textContent = rep.pass;
    $("stFail").textContent = rep.fail;
    $("stAvg").textContent = (rep.avg >= 0 ? "+" : "") + rep.avg;
    $("stMax").textContent = "+" + rep.max;
    $("stStd").textContent = rep.std;

    const points = rep.points.map(p => Object.assign({}, p, { _limits: { max: errBand.max, min: errBand.min } }));
    Charts.renderCalibBars($("chartCalibBars"), points);
    // 收敛轨迹只取有读数的点（测量失败点 measured=null 不参与坐标计算）
    Charts.renderConvergence($("chartConvergence"), rep.points.filter(p => p.measured != null && p.err != null));

    const tb = $("overListTable").querySelector("tbody");
    const hx32 = v => v != null ? fmtHex32(v) : "--";   // 功率指令验证点无寄存器字段
    const num = v => v != null ? v : "--";              // 测量失败点无读数
    if (rep.over.length) {
      tb.innerHTML = rep.over.map(o =>
        "<tr>" +
        "<td>" + o.freq + "</td><td>" + o.target + "</td><td>" + num(o.measured) + "</td>" +
        "<td class='err'>" + (o.err != null ? (o.err >= 0 ? "+" : "") + o.err : "测量失败") + "</td>" +
        "<td>" + hx32(o.scdac) + "</td><td>" + hx32(o.lpf) + "</td>" +
        "<td>" + hx32(o.res) + "</td><td>" + hx32(o.fir) + "</td>" +
        "</tr>").join("");
    } else {
      tb.innerHTML = "<tr><td colspan='8' class='dim' style='text-align:center;padding:14px'>无超差功率点，全部通过 ✓</td></tr>";
    }

    $("btnReportCsv").onclick = () => exportReport("csv", rep);
    $("btnReportJson").onclick = () => exportReport("json", rep);
  }
  function exportReport(fmt, rep) {
    const t = new Date();
    const tag = t.getFullYear() + String(t.getMonth() + 1).padStart(2, "0") + String(t.getDate()).padStart(2, "0") + "-" + t.toTimeString().slice(0, 8).replace(/:/g, "");
    // 文件名与内容随报告模式区分：功率审查报告（验证最终轮） / 校准结果报告
    const isCt = rep.reportMode === "calibtest";
    const nameBase = isCt ? "FM13RD1618_CalibTestReport_" : "FM13RD1618_CalibReport_";
    if (fmt === "csv") {
      // K≠0 时误差相对「档位+K」（校准逼近目标），CSV 注明基线偏移并附实际逼近目标列
      const kOff = rep.powerOffsetDb || 0;
      const head = "FreqMHz,TargetDbM,EffTargetDbM,MeasuredDbM,ErrorDb,Pass,SCDAC0x0C44,LPF0x0C45,RESATT0x0C46,TXFIR0x0D44";
      const hx = v => v != null ? "0x" + v.toString(16).toUpperCase().padStart(8, "0") : "--";
      const lines = rep.points.map(p =>
        [p.freq, p.target, p.effTarget != null ? p.effTarget : p.target, p.measured, p.err, p.pass ? 1 : 0,
          hx(p.scdac), hx(p.lpf), hx(p.res), hx(p.fir)].join(","));
      const csv = ["# FM13RD1618 " + (isCt ? "CalibTest(功率审查) Report" : "Calibration Report"),
        "# Verdict: " + rep.verdict + "  AvgErr: " + rep.avg + "  MaxErr: " + rep.max + "  Std: " + rep.std,
        isCt ? "# ErrWindow: [" + rep.calibTest.errMin + ", " + rep.calibTest.errMax + "] dB" : null,
        (kOff !== 0 && !isCt) ? "# PowerOffset K=" + kOff + " dB：校准误差 = 实测 − (档位 + K)；验证不叠加 K" : null,
        head].filter(x => x != null).concat(lines).join("\n");
      Api.download(nameBase + tag + ".csv", "\uFEFF" + csv, "text/csv;charset=utf-8");
      toast(isCt ? "功率审查报告 CSV 已导出" : "CSV 已导出", "ok");
    } else {
      Api.download(nameBase + tag + ".json", JSON.stringify(rep, null, 2), "application/json");
      toast(isCt ? "功率审查报告 JSON 已导出" : "JSON 已导出", "ok");
    }
  }

  /* ---------------- 手动调试历史 ---------------- */
  async function refreshHistory() {
    const r = await Api.get("/api/history");
    if (!r.ok) return;
    const rows = r.data;
    const tbody = $("histTable").querySelector("tbody");
    tbody.innerHTML = rows.map((h, i) =>
      "<tr>" +
      "<td class='dim'>" + (i + 1) + "</td>" +
      "<td>" + h.time + "</td>" +
      "<td>" + fmtHex32(h.scdac) + "</td>" +
      "<td>" + fmtHex32(h.lpf) + "</td>" +
      "<td>" + fmtHex32(h.res) + "</td>" +
      "<td>" + fmtHex32(h.fir) + "</td>" +
      "<td>" + h.measured.toFixed(2) + "</td>" +
      "<td" + (h.err != null && !inBand(h.err) ? " class='err'" : " class='ok'") + ">" + (h.err != null ? (h.err >= 0 ? "+" : "") + h.err.toFixed(2) : "--") + "</td>" +
      "<td class='dim'>" + esc(h.op) + "</td>" +
      "</tr>").join("");
  }
  function exportHistory() {
    Api.get("/api/history").then(r => {
      if (!r.ok) return;
      const head = "Time,SCDAC,LPF,RESATT,TXFIR,MeasuredDbM,ErrorDb,Op";
      const lines = r.data.map(h =>
        [h.time, "0x" + h.scdac.toString(16).toUpperCase().padStart(8, "0"),
          "0x" + h.lpf.toString(16).toUpperCase().padStart(8, "0"),
          "0x" + h.res.toString(16).toUpperCase().padStart(8, "0"),
          "0x" + h.fir.toString(16).toUpperCase().padStart(8, "0"),
          h.measured.toFixed(2), h.err != null ? h.err.toFixed(2) : "", h.op].join(","));
      Api.download("FM13RD1618_DebugHistory.csv", "\uFEFF" + head + "\n" + lines.join("\n"), "text/csv;charset=utf-8");
      toast("历史已导出", "ok");
    });
  }

  /* ---------------- 启动 ---------------- */
  async function boot() {
    await Api.init();
    initTabs();
    initAppearance();
    initTestPanel();
    initCalibControls();
    initLogControls();
    $("btnHistExport").addEventListener("click", exportHistory);
    $("btnHistClear").addEventListener("click", async () => {
      await Api.post("/api/history/clear");
      refreshHistory();
      toast("历史已清空", "ok");
    });
    // 校准完成弹窗 / 总结面板按钮
    $("btnModalReport").addEventListener("click", () => {
      $("calibModal").hidden = true;
      if ($("simpleModeToggle").checked) exitSimpleForReport(); else switchTab("report");
    });
    // 不查看报告直接继续：调回「校准」页等待下一次点击（极简模式回主界面）
    $("btnModalClose").addEventListener("click", () => {
      $("calibModal").hidden = true;
      if ($("simpleModeToggle").checked) returnSimpleHome();
      else switchTab("calib");
    });
    // 未连接警告弹窗：前往概览页做通信测试 / 关闭
    $("btnConnWarnTest").addEventListener("click", () => { $("connWarnModal").hidden = true; switchTab("overview"); });
    $("btnConnWarnClose").addEventListener("click", () => { $("connWarnModal").hidden = true; });
    $("btnGotoReport").addEventListener("click", () => switchTab("report"));
    $("btnCloseSummary").addEventListener("click", () => { $("calibSummary").hidden = true; });
    // ini 缺失引导（按钮保留，但启动检查已改为不阻断：配置页顶部 cfgIniState 会显示真实状态）
    $("btnIniGotoConfig").addEventListener("click", () => { $("iniModal").hidden = true; switchTab("config"); });
    $("btnIniUseDefault").addEventListener("click", () => { $("iniModal").hidden = true; toast("已使用默认参数继续", "ok"); });
    // OEM 校准数据读写
    $("btnOemRead").addEventListener("click", readOemData);
    $("btnOemWrite").addEventListener("click", writeOemData);
    initSimpleMode();
    initSimpleRunUI();
    await Promise.all([renderOverview(), renderFreqList(), refreshLogs(true), refreshHistory()]);
    // 启动检查：ini 是否存在。用 /api/ini/status 和 /api/config.iniExists 双重交叉验证，
    // 仅当两者都确认 ini 不存在时才弹窗（避免单一接口误报，且配置页 cfgIniState 始终显示真实状态）
    Api.get("/api/ini/status").then(async r => {
      if (!r.ok || r.data.exists) return; // 接口失败或 ini 存在 -> 不弹窗
      // ini/status 说不存在 -> 交叉验证 config.iniExists
      const rc = await Api.get("/api/config");
      if (rc.ok && rc.data.iniExists) return; // config 确认存在 -> 之前是误报，不弹窗
      $("iniModal").hidden = false;
    });
    // 恢复单步校准面板状态（刷新/重进后仍能看到进行中的单步校准）
    Api.get("/api/calibration/step/status").then(r => {
      if (!r.ok || !r.data || !r.data.active) return;
      applyStepStatus(r.data);
      stepDoneShown = false;
      if (stepPollTimer) clearInterval(stepPollTimer);
      stepPollTimer = setInterval(pollStepStatus, 500);
    });
    applyUiOptions();
    setInterval(pollStatus, 1500);
    setInterval(pollCalib, 400);
    setInterval(() => refreshLogs(false), 1200);
    setInterval(() => { const d = new Date(); $("statusRight").textContent = d.toLocaleString(); }, 1000);
    // 仅模拟模式提示（真实模式绝不出现"原型"字样，避免误导；真实模式下无任何 toast）
    if (window.__MOCK__) toast("原型预览模式（Mock 数据）已就绪", "ok");
  }

  document.addEventListener("DOMContentLoaded", boot);

  /* 供其它模块调用的刷新钩子 */
  window.App = {
    refreshConfigUI: function () { renderOverview(); renderFreqList(); },
    refreshHistory: refreshHistory,
    refreshReport: refreshReport,
    switchTab: switchTab,
    toast: toast,
    ensureConnected: ensureConnected
  };
})();
