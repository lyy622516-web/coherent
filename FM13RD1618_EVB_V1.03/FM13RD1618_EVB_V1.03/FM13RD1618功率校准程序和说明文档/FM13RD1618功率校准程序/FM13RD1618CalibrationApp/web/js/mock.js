/* ============================================================
   FM13RD1618 功率校准台 — Mock 数据层（UI 原型预览用）
   模拟：设备状态 / 校准流程 / 协议帧 / 手动调试 / 报告
   ============================================================ */
(function () {
  "use strict";

  /* ---------------- 寄存器定义 ---------------- */
  const REGS = [
    {
      key: "scdac", name: "SCDAC GAIN", addr: 0x0C44, hi: 9, lo: 8,
      label: "TXSDDAC_GAIN_CTLT",
      options: [
        { code: 0, bits: "00", gain: -20.0, desc: "-20.0 dB" },
        { code: 1, bits: "01", gain: -10.5, desc: "-10.5 dB" },
        { code: 2, bits: "10", gain: -6.0, desc: "-6.0 dB" },
        { code: 3, bits: "11", gain: -3.1, desc: "-3.1 dB" }
      ]
    },
    {
      key: "lpf", name: "LPF GAIN", addr: 0x0C45, hi: 5, lo: 4,
      label: "TXLPF_RESCTRL",
      options: [
        { code: 0, bits: "00", gain: -18.0, desc: "-18 dB" },
        { code: 1, bits: "01", gain: -12.0, desc: "-12 dB" },
        { code: 2, bits: "10", gain: -6.0, desc: "-6 dB" },
        { code: 3, bits: "11", gain: 0.0, desc: "0 dB" }
      ]
    },
    {
      key: "res", name: "RES ATT", addr: 0x0C46, hi: 7, lo: 4,
      label: "TX_IF_ATT",
      options: (function () {
        const arr = [];
        for (let i = 0; i <= 15; i++) {
          arr.push({ code: i, bits: ("0" + i.toString(16)).slice(-2).toUpperCase(), gain: -(i * 2), desc: i === 0 ? "0 dB" : "-" + (i * 2) + " dB" });
        }
        return arr;
      })()
    },
    {
      key: "fir", name: "TX_FIR_GAIN", addr: 0x0D44, hi: 6, lo: 0,
      label: "数字部分 TX_FIR_GAIN",
      options: (function () {
        const arr = [];
        for (let i = 0; i <= 127; i++) {
          let dB = 0, g = 1;
          for (let b = 0; b <= 6; b++) if ((i >> b) & 1) g += 1 / Math.pow(2, 6 - b);
          dB = 10 * Math.log10(g);
          arr.push({ code: i, bits: i.toString(16).toUpperCase().padStart(2, "0"), gain: dB, desc: "0x" + i.toString(16).toUpperCase() + "  +" + dB.toFixed(2) + " dB" });
        }
        return arr;
      })()
    }
  ];

  /* ---------------- 配置（默认值） ---------------- */
  const DEFAULT_CONFIG = {
    freqPoints: [915.25, 920.625, 924.375],
    pwrMin: 0, pwrMax: 36, pwrStep: 1,
    errMax: 0.5, errMin: -0.5,
    cwSettleMs: 100,
    coolDownMs: 100,
    maxIterations: 6,
    firCenter: 0x44, firRadius: 16, firFineRounds: 3, gearTries: 4,
    anchorEnable: true, rtCompEnable: true, anchorShapeWarnDb: 0.5,
    highPwrDbm: 30, highPwrFactor: 2,
    seedCheckTolDb: 5,
    seed: { scdac: 0x300, lpf: 0x30, res: 0x0, fir: 0x44, freqKhz: 0, power: 0 },
    restore: { c44: 0x141, c45: 0x65, c46: 0x30, d44: 0x44 },
    reader: { com: "COM14", baud: 115200 },
    meter: { enable: true, type: "N1911A", visaAddr: "", lineLoss: 20, saSpan: 1000000, saRbw: 30000, saAttAuto: true, saRlev: 4, saScale: 5, viewMode: true },
    calibTest: { enable: true, calibAgain: false, calibCountMax: 3, errMin: -0.1, errMax: 0.7, resetWaitMs: 1500, antChannel: 0, firTuneTolDb: 1.5 },
    gain: {
      scdac: "00:-20,01:-10.5,10:-6.0,11:-3.1",
      lpf: "00:-18,01:-12,10:-6,11:0",
      resStepDb: 2,
      firDefault: "0x44",
      firMin: 0x20,
      firMax: 0x60
    },
    oem: { saveEnable: true, baseAddr: 0x1076, addrStep: 4, fields: "0x0C44,0x0D44,0x0C46,0x0C45" },
    seedTable: { enable: true, path: "" },
    deltaRegWrite: false,
    simpleMode: false,
    ui: { showScanTab: false }
  };

  /* ---------------- 工具函数 ---------------- */
  function setBits(val, hi, lo, code) {
    const mask = ((1 << (hi - lo + 1)) - 1) << lo;
    return (val & ~mask) | ((code << lo) & mask);
  }
  function getBits(val, hi, lo) { return (val >>> lo) & ((1 << (hi - lo + 1)) - 1); }
  function bcc(buf) {
    let c = 0;
    for (let i = 1; i < buf.length - 2; i++) c ^= buf[i];
    return c & 0xFF;
  }
  function hex(buf) {
    return buf.map(b => ("0" + b.toString(16)).slice(-2).toUpperCase()).join(" ");
  }
  function frame(ins, pid, p0, data) {
    const body = [0x05, ins, pid, p0].concat(data);
    const len = body.length;
    const buf = [0x02, 0x00, 0x01, len & 0xFF, (len >> 8) & 0xFF].concat(body);
    buf.push(bcc(buf), 0x03);
    return buf;
  }
  function resp(ins, sta, data) {
    const body = [0x85, ins, 0x00, sta].concat(data || []);
    const len = body.length;
    const buf = [0x02, 0x00, 0x01, len & 0xFF, (len >> 8) & 0xFF].concat(body);
    buf.push(bcc(buf), 0x03);
    return buf;
  }
  function now() {
    const d = new Date();
    return d.toTimeString().slice(0, 8) + "." + String(d.getMilliseconds()).padStart(3, "0");
  }
  function rnd(a, b) { return a + Math.random() * (b - a); }

  /* ---------------- 状态 ---------------- */
  let regValues = { scdac: 0x000, lpf: 0x000, res: 0x000, fir: 0x44 };

  let config = loadConfig();
  /* OEM 校准数据存储（模拟 OEM 区，0~36dBm 共 37 档 × 4 个 U32） */
  let oemStore = Array.from({ length: 37 }, () => ({ reg44: 0, reg45: 0, reg46: 0, fir: 0 }));
  let state = {
    readerConnected: true,
    meterConnected: true,
    deviceConnected: true,
    cwOn: false,
    freq: config.freqPoints[0],
    calibRunning: false,
    calibPaused: false,
    calibAborted: false,
    progress: 0,
    totalPoints: 0,
    currentPoint: 0,
    currentTarget: null,
    currentMeasured: null,
    steps: [],
    calibPoints: [],   // 本次校准每个点的记录
    verifyPoints: [],  // 重复验证记录
    logsCount: 0,
    iniExists: (function () { try { return !!localStorage.getItem("FM13RD1618_ini_created"); } catch (e) { return false; } })(),
    // 单步校准状态（mock 简化）
    stepActive: false, stepDone: false, stepIdx: 0, stepPhase: "Idle", stepPoints: [],
    // 功率扫描状态（mock 简化）
    scanRunning: false, scanPts: []
  };

  function markIniCreated() {
    state.iniExists = true;
    try { localStorage.setItem("FM13RD1618_ini_created", "1"); } catch (e) { /* ignore */ }
  }
  let logs = [];
  let logId = 0;
  let history = [];
  let calibTimer = null;

  function loadConfig() {
    try {
      const s = localStorage.getItem("FM13RD1618_cfg");
      if (s) { const c = JSON.parse(s); return Object.assign({}, DEFAULT_CONFIG, c); }
    } catch (e) { /* ignore */ }
    return JSON.parse(JSON.stringify(DEFAULT_CONFIG));
  }
  function saveConfig() {
    try { localStorage.setItem("FM13RD1618_cfg", JSON.stringify(config)); } catch (e) { /* ignore */ }
  }

  function pushLog(channel, dir, hexStr, desc) {
    logs.push({ id: ++logId, time: now(), channel: channel, dir: dir, hex: hexStr, desc: desc });
    state.logsCount++;
    if (logs.length > 4000) logs.splice(0, logs.length - 4000);
  }

  /* 读写器帧日志（真实协议格式） */
  function logReaderWrite(reg, val32) {
    const d = [reg & 0xFF, (reg >> 8) & 0xFF, (reg >> 16) & 0xFF, 0x00,
      val32 & 0xFF, (val32 >> 8) & 0xFF, (val32 >> 16) & 0xFF, (val32 >>> 24) & 0xFF];
    pushLog("reader", "tx", hex(frame(0x52, 0x00, 0x00, d)),
      "RegWrite RFID 0x" + reg.toString(16).toUpperCase().padStart(4, "0") + " = 0x" + val32.toString(16).toUpperCase().padStart(8, "0"));
    pushLog("reader", "rx", hex(resp(0x52, 0x00, null)), "OK");
  }
  function logLockFreq(khz) {
    const d1 = [0x0A, 0x01, 0x00, 0x00, khz & 0xFF, (khz >> 8) & 0xFF, (khz >> 16) & 0xFF, (khz >>> 24) & 0xFF];
    pushLog("reader", "tx", hex(frame(0x52, 0x00, 0x01, d1)), "HOST 0x010A = " + khz + " kHz（锁频）");
    pushLog("reader", "rx", hex(resp(0x52, 0x00, null)), "OK");
    const d2 = [0x08, 0x01, 0x00, 0x00, 0x01, 0x01, 0x00, 0x00];
    pushLog("reader", "tx", hex(frame(0x52, 0x00, 0x01, d2)), "HOST 0x0108 = 0x0101（精确频率）");
    pushLog("reader", "rx", hex(resp(0x52, 0x00, null)), "OK");
    const d3 = [0x00, 0xF0, 0x00, 0x00, 0x27, 0x00, 0x00, 0x00];
    pushLog("reader", "tx", hex(frame(0x52, 0x00, 0x01, d3)), "HOST 0xF000 = 0x27（CMD_SET_FREQUENCY）");
    pushLog("reader", "rx", hex(resp(0x52, 0x00, null)), "OK");
  }
  function logCW(on) {
    const d = on
      ? [0x00, 0xF0, 0x00, 0x00, 0x0A, 0x00, 0x00, 0x00]  // HOST 0xF000 = 0x0A（开场）
      : [0x00, 0xF0, 0x00, 0x00, 0x18, 0x00, 0x00, 0x00]; // HOST 0xF000 = 0x18（关场）
    pushLog("reader", "tx", hex(frame(0x52, 0x00, 0x01, d)),
      on ? "CW 开场（HOST 0xF000=0x0A）" : "CW 关场（HOST 0xF000=0x18）");
    pushLog("reader", "rx", hex(resp(0x52, 0x00, null)), "OK");
  }
  function logOEMWrite(addr, val32) {
    const d = [addr & 0xFF, (addr >> 8) & 0xFF, (addr >> 16) & 0xFF, 0x00,
      val32 & 0xFF, (val32 >> 8) & 0xFF, (val32 >> 16) & 0xFF, (val32 >>> 24) & 0xFF];
    pushLog("reader", "tx", hex(frame(0x52, 0x00, 0x02, d)),
      "OEM 写 0x" + addr.toString(16).toUpperCase().padStart(4, "0") + " = 0x" + val32.toString(16).toUpperCase().padStart(8, "0"));
    pushLog("reader", "rx", hex(resp(0x52, 0x00, null)), "OK");
  }
  function logMeterMeasure(measured) {
    pushLog("meter", "tx", "FETCh:SCALar:POWer:AC?", "功率计取数");
    pushLog("meter", "rx", "+" + measured.toFixed(8).replace(/0+$/, "") + "E+01", "读数 " + measured.toFixed(2) + " dBm");
  }

  /* ---------------- 增益模型 ---------------- */
  function gainOf(regKey, code) {
    const r = REGS.find(x => x.key === regKey);
    const o = r.options.find(x => x.code === code);
    return o ? o.gain : 0;
  }
  function totalAtten(combo) {
    return gainOf("scdac", combo.scdac) + gainOf("lpf", combo.lpf) + gainOf("res", combo.res);
  }
  /* 按目标衰减枚举最近组合（模拟部分） */
  function nearestCombo(targetAtten) {
    let best = null, bestDiff = 1e9;
    for (let s = 0; s < 4; s++) for (let l = 0; l < 4; l++) for (let r = 0; r < 16; r++) {
      const att = totalAtten({ scdac: s, lpf: l, res: r });
      const diff = Math.abs(att - targetAtten);
      if (diff < bestDiff) { bestDiff = diff; best = { scdac: s, lpf: l, res: r }; }
    }
    return best;
  }
  const BASE_MAX_DBM = 51; // 模拟：衰减组合全零时的最大输出基线（覆盖 0~36dBm 目标）

  /* 按目标功率推算寄存器组合：FIR 固定 0x44 优先，精度不足再含 FIR 全枚举 */
  function calcRegsFor(target) {
    const need = target - BASE_MAX_DBM; // 期望的总增益（衰减+FIR 增益）
    let best = null, bestDiff = 1e9;
    for (let s = 0; s < 4; s++) for (let l = 0; l < 4; l++) for (let r = 0; r < 16; r++) {
      const att = totalAtten({ scdac: s, lpf: l, res: r }) + gainOf("fir", 0x44);
      const diff = Math.abs(att - need);
      if (diff < bestDiff) { bestDiff = diff; best = { scdac: s, lpf: l, res: r, fir: 0x44 }; }
    }
    if (bestDiff <= 0.35) return best; // 固定 0x44 已足够
    best = null; bestDiff = 1e9;
    for (let s = 0; s < 4; s++) for (let l = 0; l < 4; l++) for (let r = 0; r < 16; r++) for (let f = 0; f <= 127; f++) {
      const att = totalAtten({ scdac: s, lpf: l, res: r }) + gainOf("fir", f);
      const diff = Math.abs(att - need);
      if (diff < bestDiff) { bestDiff = diff; best = { scdac: s, lpf: l, res: r, fir: f }; }
    }
    return best;
  }
  function regsToValues(combo) {
    let v = { scdac: 0, lpf: 0, res: 0, fir: 0 };
    v.scdac = setBits(v.scdac, 9, 8, combo.scdac);
    v.lpf = setBits(v.lpf, 5, 4, combo.lpf);
    v.res = setBits(v.res, 7, 4, combo.res);
    v.fir = setBits(v.fir, 6, 0, combo.fir == null ? 0x44 : combo.fir);
    return v;
  }
  function comboFromValues(v) {
    return { scdac: getBits(v.scdac, 9, 8), lpf: getBits(v.lpf, 5, 4), res: getBits(v.res, 7, 4), fir: getBits(v.fir, 6, 0) };
  }
  function simulateMeasured(target, combo, iter) {
    const firExtra = gainOf("fir", combo.fir == null ? 0x44 : combo.fir);
    const base = BASE_MAX_DBM + totalAtten(combo) + firExtra + rnd(-0.15, 0.15); // 模型自洽
    const residual = (1 / (iter + 1)) * rnd(-0.5, 0.5); // 迭代残差逐渐减小
    return Math.max(-40, base + residual);
  }

  /* ---------------- 校准流程模拟 ---------------- */
  function calibPointList() {
    const pts = [];
    for (let f of config.freqPoints) {
      for (let p = config.pwrMax; p >= config.pwrMin - 1e-9; p -= config.pwrStep) {
        pts.push({ freq: f, target: Math.round(p * 100) / 100 });
      }
    }
    return pts;
  }

  function addStep(text, cls) {
    state.steps.unshift({ text: text, cls: cls || "" });
    if (state.steps.length > 60) state.steps.pop();
  }

  function startCalibration() {
    if (state.calibRunning) return;
    state.calibRunning = true;
    state.calibPaused = false;
    state.calibAborted = false;
    state.calibPoints = [];
    state.verifyPoints = [];
    state.currentPoint = 0;
    state.progress = 0;
    state.currentTarget = null;
    state.currentMeasured = null;
    state.steps = [];
    state.runId = (state.runId || 0) + 1;   // 本轮运行标识（与真实后端 runId 对齐）
    const list = calibPointList();
    state.totalPoints = list.length;
    addStep("校准开始：共 " + list.length + " 个功率点 × " + config.freqPoints.length + " 频率", "run");

    let idx = 0;
    function tick() {
      if (state.calibAborted) { state.calibRunning = false; state.calibAborted = false; addStep("校准已中止", "err"); return; }
      if (state.calibPaused) { calibTimer = setTimeout(tick, 150); return; }
      if (idx >= list.length) {
        state.calibRunning = false;
        state.progress = 100;
        addStep("校准完成，生成报告", "done");
        if (config.oem.saveEnable) { state.moduleReset = true; addStep("校准结果已固化到 OEM → 模组已复位", "done"); }
        pushLog("meter", "rx", "——", "校准流程结束");
        return;
      }
      const pt = list[idx];
      state.freq = pt.freq;
      state.currentTarget = pt.target;
      state.currentPoint = idx + 1;
      state.progress = Math.round((idx / list.length) * 100);
      runPoint(pt, idx, function (ok, rec) {
        idx++;
        tick();
      });
    }
    calibTimer = setTimeout(tick, 300);
  }

  function runPoint(pt, idx, done) {
    const khz = Math.round(pt.freq * 1000);
    addStep("[" + pt.freq + "MHz] 锁定频率 " + khz + " kHz", "");
    logLockFreq(khz);

    addStep("[" + pt.freq + "MHz] 目标 " + pt.target + " dBm，推算寄存器组合", "");
    let combo = calcRegsFor(pt.target);
    let vals = regsToValues(combo);
    addStep("[" + pt.freq + "MHz] 推算：SCDAC=" + combo.scdac + " LPF=" + combo.lpf + " RES=" + combo.res + " FIR=0x" + combo.fir.toString(16).toUpperCase(), "run");

    let measured = null, iterations = 0;
    const maxIter = config.maxIterations || 6;

    function iter() {
      iterations++;
      if (state.calibAborted) { done(false, null); return; }

      // ① 写功率寄存器：模拟 0x0C46→0x0C45→0x0C44，再数字 0x0D44
      Object.keys(vals).forEach(k => { regValues[k] = vals[k]; });
      logReaderWrite(0x0C46, vals.res);
      logReaderWrite(0x0C45, vals.lpf);
      logReaderWrite(0x0C44, vals.scdac);
      logReaderWrite(0x0D44, vals.fir);

      // ② 开场（协议帧 HOST 0xF000=0x0A）→ ③ 等待场建立 → ④ 测量 → ⑤ 测量结束即关场
      state.cwOn = true; logCW(true);
      addStep("等待 CW 场建立 " + (config.cwSettleMs || 100) + " ms…", "");
      measured = simulateMeasured(pt.target, combo, iterations - 1);
      state.currentTarget = pt.target;
      state.currentMeasured = measured;
      logMeterMeasure(measured);
      state.cwOn = false; logCW(false);
      addStep("测量结束，CW 已关场", "run");
      const err = measured - pt.target;
      addStep("实测 " + measured.toFixed(2) + " dBm，误差 " + (err >= 0 ? "+" : "") + err.toFixed(2) + " dB" +
        (err >= config.errMin && err <= config.errMax ? " ✓ 达标" : " → 微调"), err >= config.errMin && err <= config.errMax ? "done" : "");

      const ok = err >= config.errMin && err <= config.errMax;
      if (ok || iterations >= maxIter) {
        addStep("冷却 " + (config.coolDownMs || 100) + " ms…", "");
        setTimeout(() => {
          const rec = {
            freq: pt.freq, target: pt.target, measured: Math.round(measured * 100) / 100,
            err: Math.round(err * 100) / 100,
            scdac: vals.scdac, lpf: vals.lpf, res: vals.res, fir: vals.fir,
            pass: ok, iterations: iterations
          };
          state.calibPoints.push(rec);
          // 模拟写入 OEM 校准数据（按档位四舍五入到整数 dBm）
          if (config.oem.saveEnable && pt.target >= 0 && pt.target <= 36) {
            const dbm = Math.round(pt.target);
            oemStore[dbm] = { reg44: vals.scdac, reg45: vals.lpf, reg46: vals.res, fir: vals.fir };
            const base = (config.oem.baseAddr || 0x1076) + dbm * (config.oem.addrStep || 4);
            logOEMWrite(base, vals.scdac);
            logOEMWrite(base + 1, vals.fir);
            logOEMWrite(base + 2, vals.res);
            logOEMWrite(base + 3, vals.lpf);
          }
          addStep("[" + pt.freq + "MHz] " + pt.target + " dBm " + (ok ? "通过" : "失败"), ok ? "done" : "err");
          done(ok, rec);
        }, Math.min(config.coolDownMs || 100, 500));
        return;
      }
      // 推算已最优，仅做 FIR 收尾微调（残差收敛）
      const firStep = Math.max(1, Math.round(Math.abs(err) / 0.12));
      const dir = err > 0 ? -1 : 1;
      const newFir = Math.max(0, Math.min(127, combo.fir + dir * firStep));
      combo = { scdac: combo.scdac, lpf: combo.lpf, res: combo.res, fir: newFir };
      vals = regsToValues(combo);
      addStep("微调 TX_FIR（第 " + iterations + " 次迭代）…", "run");
      calibTimer = setTimeout(iter, 160);
    }
    calibTimer = setTimeout(iter, 200);
  }

  function abortCalibration() {
    state.calibAborted = true;
    state.cwOn = false;
  }

  /* ---------------- 手动调试 ---------------- */
  function writeRegisters(values) {
    Object.keys(values).forEach(k => { regValues[k] = values[k]; });
    logReaderWrite(0x0C44, regValues.scdac);
    logReaderWrite(0x0C45, regValues.lpf);
    logReaderWrite(0x0C46, regValues.res);
    logReaderWrite(0x0D44, regValues.fir);
    return { scdac: regValues.scdac, lpf: regValues.lpf, res: regValues.res, fir: regValues.fir };
  }
  function measureOnce() {
    const combo = comboFromValues(regValues);
    const m = simulateMeasured(35, combo, 0);
    logMeterMeasure(m);
    return Math.round(m * 100) / 100;
  }
  function pushHistory(op, target, measured) {
    const m = measured != null ? measured : measureOnce();
    const rec = {
      time: now(), scdac: regValues.scdac, lpf: regValues.lpf, res: regValues.res, fir: regValues.fir,
      measured: m, err: target != null ? Math.round((m - target) * 100) / 100 : null, op: op
    };
    history.unshift(rec);
    if (history.length > 500) history.pop();
    return rec;
  }

  /* ---------------- 报告统计 ---------------- */
  function buildReport() {
    const pts = state.calibPoints;
    if (!pts.length) return null;
    const errs = pts.map(p => p.err);
    const sum = errs.reduce((a, b) => a + b, 0);
    const avg = sum / errs.length;
    const std = Math.sqrt(errs.reduce((a, b) => a + (b - avg) * (b - avg), 0) / errs.length);
    const pass = pts.filter(p => p.pass).length;
    const fail = pts.length - pass;
    const maxAbs = Math.max.apply(null, errs.map(e => Math.abs(e)));
    return {
      freq: config.freqPoints,
      total: pts.length, pass: pass, fail: fail,
      avg: Math.round(avg * 100) / 100,
      max: Math.round(maxAbs * 100) / 100,
      std: Math.round(std * 100) / 100,
      verdict: fail === 0 ? "PASS" : "FAIL",
      points: pts,
      over: pts.filter(p => !p.pass)
    };
  }

  /* ---------------- Mock 路由 ---------------- */
  function delay(cb) { setTimeout(cb, 60 + Math.random() * 120); }

  // 单步校准状态（mock 简化）
  function mockStepStatus() {
    const pts = state.stepPoints || [];
    const idx = Math.min(state.stepIdx, pts.length - 1);
    const pt = pts[idx] || { freq: config.freqPoints[0], target: config.pwrMax };
    return {
      active: state.stepActive, done: state.stepDone,
      currentPoint: idx + 1, totalPoints: pts.length,
      freq: pt.freq, target: pt.target, measured: state.currentMeasured,
      err: null, ok: null, iter: 0, phase: state.stepPhase,
      nextAction: state.stepDone ? "已完成" : (state.stepActive ? "点击单步执行推进" : "未启动"),
      steps: (state.steps || []).slice(0, 30),
      regs: regValues
    };
  }

  const routes = {
    "GET /api/status": function (cb) {
      delay(() => cb({ ok: true, data: {
        readerConnected: state.readerConnected,
        meterConnected: state.meterConnected,
        deviceConnected: state.deviceConnected,
        meterEnabled: config.meter.enable !== false,
        readerCom: config.reader.com,
        meterType: config.meter.type,
        meterAddr: config.meter.visaAddr || "USB0::0x0957::0x1A19::MY50001234::0::INSTR",
        cwOn: state.cwOn,
        freq: state.freq,
        calibRunning: state.calibRunning,
        calibPaused: state.calibPaused,
        lineLoss: config.meter.lineLoss
      } }));
    },
    "GET /api/registers": function (cb) {
      delay(() => cb({ ok: true, data: regsToValues(regValues) }));
    },
    "GET /api/config": function (cb) {
      delay(() => cb({ ok: true, data: Object.assign({}, config, {
        iniExists: state.iniExists,
        iniPath: state.iniExists ? "FM13RD1618Calibration.ini（模拟）" : ""
      }) }));
    },
    "POST /api/config": function (cb, body) {
      config = Object.assign({}, config, body);
      saveConfig();
      markIniCreated();
      delay(() => cb({ ok: true, data: config, msg: "配置已保存" }));
    },
    "POST /api/config/reset": function (cb) {
      config = JSON.parse(JSON.stringify(DEFAULT_CONFIG));
      saveConfig();
      markIniCreated();
      delay(() => cb({ ok: true, data: config, msg: "已恢复默认配置" }));
    },
    "GET /api/calibration/points": function (cb) {
      delay(() => cb({ ok: true, data: calibPointList() }));
    },
    "POST /api/calibration/start": function (cb) {
      startCalibration();
      cb({ ok: true, data: { running: true } });
    },
    "POST /api/calibration/pause": function (cb) {
      state.calibPaused = true; cb({ ok: true });
    },
    "POST /api/calibration/resume": function (cb) {
      state.calibPaused = false; cb({ ok: true });
    },
    "POST /api/calibration/abort": function (cb) {
      abortCalibration(); cb({ ok: true });
    },
    /* 单步校准（mock：简化状态机，仅返回状态结构） */
    "POST /api/calibration/step/start": function (cb) {
      if (state.stepActive) { cb({ ok: true, data: { started: false } }); return; }
      state.stepActive = true; state.stepDone = false; state.stepIdx = 0; state.stepPhase = "Idle";
      state.stepPoints = calibPointList();
      cb({ ok: true, data: { started: true } });
    },
    "POST /api/calibration/step/next": function (cb) {
      delay(() => {
        if (!state.stepActive) { cb({ ok: true, data: { ok: false, error: "未启动" } }); return; }
        const phases = ["LockFreq","CalcInit","CWOn","WriteRegs","WaitSettle","Measure","Judge","CWOff","NextPoint"];
        const pi = phases.indexOf(state.stepPhase);
        state.stepPhase = pi < phases.length - 1 ? phases[pi + 1] : "Done";
        if (state.stepPhase === "Done") { state.stepActive = false; state.stepDone = true; }
        cb({ ok: true, data: mockStepStatus() });
      });
    },
    "POST /api/calibration/step/reset": function (cb) { state.stepActive = false; state.stepDone = false; state.stepPhase = "Idle"; cb({ ok: true }); },
    "GET /api/calibration/step/status": function (cb) {
      delay(() => cb({ ok: true, data: mockStepStatus() }));
    },
    "GET /api/calibration/progress": function (cb) {
      delay(() => cb({ ok: true, data: {
        running: state.calibRunning,
        paused: state.calibPaused,
        progress: state.progress,
        currentPoint: state.currentPoint,
        totalPoints: state.totalPoints,
        target: state.currentTarget,
        measured: state.currentMeasured,
        freq: state.freq,
        cwOn: state.cwOn,
        moduleReset: !!state.moduleReset,
        steps: state.steps.slice(0, 30),
        regs: regsToValues(regValues),
        runId: state.runId || 0,     // 与真实后端对齐：本轮运行标识（前端区分遗留完成态）
        error: ""                    // 模拟流程不异常终止
      } }));
    },
    "GET /api/ini/status": function (cb) {
      delay(() => cb({ ok: true, data: { exists: state.iniExists } }));
    },
    "POST /api/ini/import": function (cb, body) {
      delay(() => { state.iniExists = true; cb({ ok: true, data: { ok: true, exists: true, path: "mock://FM13RD1618Calibration.ini" } }); });
    },
    "GET /api/oem/caldata": function (cb) {
      delay(() => cb({ ok: true, data: {
        baseAddr: config.oem.baseAddr || 0x1076,
        addrStep: config.oem.addrStep || 4,
        fields: config.oem.fields || "0x0C44,0x0D44,0x0C46,0x0C45",
        entries: oemStore.map((e, i) => ({ dbm: i, reg44: e.reg44, reg45: e.reg45, reg46: e.reg46, fir: e.fir }))
      } }));
    },
    "POST /api/oem/caldata": function (cb, body) {
      (body.entries || []).forEach(en => {
        const i = Math.round(en.dbm);
        if (i >= 0 && i <= 36) {
          oemStore[i] = { reg44: en.reg44, reg45: en.reg45, reg46: en.reg46, fir: en.fir };
          const base = (config.oem.baseAddr || 0x1076) + i * (config.oem.addrStep || 4);
          logOEMWrite(base, en.reg44);
          logOEMWrite(base + 1, en.fir);
          logOEMWrite(base + 2, en.reg46);
          logOEMWrite(base + 3, en.reg45);
        }
      });
      delay(() => cb({ ok: true, msg: "OEM 校准数据已回写" }));
    },
    "GET /api/logs": function (cb, body, q) {
      delay(() => {
        let arr = logs;
        if (q.channel && q.channel !== "all") arr = arr.filter(l => l.channel === q.channel);
        if (q.dir && q.dir !== "all") arr = arr.filter(l => l.dir === q.dir);
        if (q.q) { const s = q.q.toLowerCase(); arr = arr.filter(l => l.hex.toLowerCase().indexOf(s) >= 0 || (l.desc || "").toLowerCase().indexOf(s) >= 0); }
        cb({ ok: true, data: arr.slice(-400).reverse() });
      });
    },
    "POST /api/logs/clear": function (cb) { logs = []; cb({ ok: true }); },
    /* 通信测试 */
    "POST /api/test/reader": function (cb) {
      delay(() => cb({ ok: true, data: { ok: true, detail: "通信正常：发送 0x10 收到 0x10（模拟串口 " + config.reader.com + " @" + config.reader.baud + "）" } }));
    },
    "POST /api/test/meter": function (cb) {
      delay(() => cb({ ok: true, data: { ok: true, detail: "通信正常，IDN: AGILENT TECHNOLOGIES,N1911A,MY50001234,SIM" } }));
    },
    "POST /api/connect": function (cb) {
      delay(() => {
        state.readerConnected = true; state.meterConnected = true; state.deviceConnected = true;
        const mEn = config.meter.enable !== false;
        cb({ ok: true, data: {
          reader: true, readerDetail: "已连接 " + config.reader.com,
          meter: mEn, meterEnabled: mEn,
          meterDetail: mEn ? "已连接 " + (config.meter.visaAddr || "USB0::0x0957::0x1A19::MY50001234::0::INSTR") : "未启用（配置 [Meter] Enable=false）"
        } });
      });
    },
    "POST /api/disconnect": function (cb) {
      delay(() => {
        // 模拟断开：关场、清连接标志
        if (state.cwOn) { state.cwOn = false; logCW(false); }
        state.calibRunning = false; state.calibPaused = false;
        state.readerConnected = false; state.meterConnected = false; state.deviceConnected = false;
        state.currentMeasured = null;
        cb({ ok: true, data: { ok: true, detail: "已断开读写器与功率计（模拟）" } });
      });
    },
    /* 手动调试"一键存为标定值"：当前寄存器值 + 当前锁频频率 + 当前实测功率（功率用于锚点发射校验） */
    "POST /api/registers/save-seed": function (cb, body) {
      delay(() => {
        const pwr = (body && body.measured) ? body.measured : 0;
        config.seed = Object.assign({}, regValues, { fir: regValues.fir & 0x7F, freqKhz: state.lockFreqKhz || 0, power: pwr });
        const desc = "标定值 " + regValues.scdac + "/" + regValues.lpf + "/" + regValues.res + "/0x" + regValues.fir.toString(16).toUpperCase() +
          (state.lockFreqKhz ? " @ " + state.lockFreqKhz + " kHz" : "（未锁频，频率未保存）") +
          (pwr > 0 ? "，参考功率 " + pwr.toFixed(2) + " dBm" : "（无参考功率）");
        cb({ ok: true, data: { ok: true, seed: config.seed, desc: desc } });
      });
    },
    "POST /api/reader/lockfreq": function (cb, body) {
      const fm = body && body.freqMhz ? body.freqMhz : 0;
      if (!fm || fm < 840 || fm > 960) { delay(() => cb({ ok: true, data: { ok: false, detail: "频率无效（模拟）" } })); return; }
      const khz = Math.round(fm * 1000);
      state.lockFreqKhz = khz;
      logLockFreq(khz);
      delay(() => cb({ ok: true, data: { ok: true, freqKhz: khz } }));
    },
    "POST /api/cw/on": function (cb) {
      state.cwOn = true; logCW(true);
      // 模拟后端：开场后固定延时 150ms 测量一次当前实际功率
      delay(() => {
        const m = measureOnce();
        state.currentMeasured = m;
        cb({ ok: true, data: { cwOn: true, measured: m, measuredOk: true } });
      });
    },
    "POST /api/cw/off": function (cb) { state.cwOn = false; logCW(false); cb({ ok: true, data: { cwOn: false } }); },
    "POST /api/meter/measure": function (cb) {
      if (config.meter.enable === false) {
        delay(() => cb({ ok: false, error: "功率计未启用（配置 [Meter] Enable=false），请在配置中启用功率计" }));
        return;
      }
      delay(() => {
        const m = measureOnce();
        state.currentMeasured = m;
        cb({ ok: true, data: { measured: m } });
      });
    },
    "POST /api/registers/write": function (cb, body) {
      delay(() => {
        const v = writeRegisters(body.values || body);
        // 模拟后端：写入后回读；若开场状态则延时测量
        let measured = 0, measuredOk = false;
        if (state.cwOn) { measured = measureOnce(); measuredOk = true; state.currentMeasured = measured; }
        cb({ ok: true, data: { registers: v, measured: measured, measuredOk: measuredOk } });
      });
    },
    "GET /api/history": function (cb) {
      delay(() => cb({ ok: true, data: history.slice(0, 200) }));
    },
    "POST /api/history/clear": function (cb) { history = []; cb({ ok: true }); },
    "POST /api/history/record": function (cb, body) {
      delay(() => cb({ ok: true, data: pushHistory(body.op || "手动调整", body.target != null ? body.target : null, body.measured != null ? body.measured : null) }));
    },
    /* 功率扫描（mock：直接生成模拟点，便于界面原型调试） */
    "POST /api/scan/start": function (cb, body) {
      if (state.scanRunning) { delay(() => cb({ ok: true, data: { started: false, error: "扫描进行中" } })); return; }
      state.scanRunning = true;
      state.scanPts = [];
      const pmax = body.pwrMax || 30, pmin = body.pwrMin || 15, stp = body.step || 1;
      let t = pmax, i = 0;
      const timer = setInterval(() => {
        if (t < pmin - 1e-9 || !state.scanRunning) { clearInterval(timer); state.scanRunning = false; return; }
        const m = t + (Math.random() - 0.45) * 0.8;
        state.scanPts.unshift({ target: Math.round(t * 100) / 100, measured: Math.round(m * 100) / 100,
          err: Math.round((m - t) * 100) / 100, scdac: 0x300, lpf: 0x30, res: (i * 2) << 4, fir: 0x44 });
        t = Math.round((t - stp) * 100) / 100; i++;
      }, 350);
      delay(() => cb({ ok: true, data: { started: true } }));
    },
    "POST /api/scan/stop": function (cb) { state.scanRunning = false; delay(() => cb({ ok: true })); },
    "GET /api/scan/status": function (cb) {
      delay(() => cb({ ok: true, data: { running: !!state.scanRunning, count: (state.scanPts || []).length, points: state.scanPts || [] } }));
    },
    "GET /api/coms": function (cb) {
      delay(() => cb({ ok: true, data: [{ name: "COM3", desc: "USB-SERIAL CH340 (读写器)" }, { name: "COM4", desc: "USB Serial Port (功率计)" }] }));
    },
    "GET /api/discover/meter": function (cb) {
      delay(() => cb({ ok: true, data: [
        { address: "USB0::0x0957::0x1A19::MY50001234::0::INSTR", name: "N1911A Power Meter" },
        { address: "GPIB0::1::INSTR", name: "N1912A Power Meter" }
      ] }));
    },
    /* ---------------- 功率遍历（演示数据：SCDAC/LPF/RES 抽样组合 × FIR 曲线） ---------------- */
    "GET /api/sweep/status": function (cb) {
      delay(() => cb({ ok: true, data: {
        running: false, paused: false, done: 0, total: 0, pct: 0, etaSec: 0,
        current: "", lastError: "", lastRow: null,
        table: { path: "FM13RD1618SweepTable.csv", points: sweepDemo().length, loaded: true },
        params: {
          freqMhz: 915.25, firMin: 0x34, firMax: 0x54, firStep: 2,
          scdacList: "2,3", lpfList: "2,3", resList: "0,2,4,6,8",
          measureCnt: 1, settleMs: 100, intervalMs: 100,
          pwrHighEnable: false, pwrHigh: 33, pwrLowEnable: false, pwrLow: 15, totalPoints: 165
        }
      } }));
    },
    "GET /api/calibtest/status": function (cb) {
      delay(() => cb({ ok: true, data: {
        running: false, done: false, round: 0, totalRounds: 3, verdict: "",
        enabled: true, errMin: -0.1, errMax: 0.7, calibAgain: false,
        points: [], rounds: []
      } }));
    },
    "GET /api/table/info": function (cb) {
      delay(() => cb({ ok: true, data: {
        file: "FM13RD1618SweepTable.csv", path: "FM13RD1618SweepTable.csv",
        points: sweepDemo().length, fileTime: "2026-09-14 12:00",
        freqMatch: true, apertureRows: sweepDemo().length, apertureFir: "0x34~0x54",
        anchored: true, dLow: 0.12, dHigh: -0.08, shapeWarn: false
      } }));
    },
    "GET /api/sweep/points": function (cb) {
      delay(() => cb({ ok: true, data: sweepDemo() }));
    },
    "POST /api/sweep/start": function (cb) {
      delay(() => cb({ ok: true, data: { ok: true, total: 8448, resumed: 0 } }));
    },
    "POST /api/sweep/stop": function (cb) { delay(() => cb({ ok: true, data: null })); },
    "POST /api/sweep/pause": function (cb) { delay(() => cb({ ok: true, data: null })); },
    "POST /api/sweep/resume": function (cb) { delay(() => cb({ ok: true, data: null })); },
    "POST /api/sweep/reload": function (cb) { delay(() => cb({ ok: true, data: { ok: true, points: sweepDemo().length } })); },
    "POST /api/sweep/import": function (cb) {
      delay(() => cb({ ok: true, data: { ok: true, points: sweepDemo().length, skipped: 0, path: "FM13RD1618SweepTable.csv" } }));
    },
    "GET /api/sweep/export": function (cb) {
      const rows = sweepDemo();
      const csv = "; FM13RD1618 功率遍历参考表 v1（模拟演示数据）\r\nSCDAC,LPF,RES,FIR,PowerDbm,FreqMHz\r\n" +
        rows.map(r => [r.s, r.l, r.r, "0x" + r.f.toString(16).toUpperCase(), r.power.toFixed(2), r.freq].join(",")).join("\r\n");
      delay(() => cb({ ok: true, data: { content: csv, points: rows.length } }));
    },
    "GET /api/report": function (cb) {
      delay(() => cb({ ok: true, data: buildReport() }));
    }
  };

  /* 功率遍历演示数据：按理论增益模型生成（SCDAC/LPF 增益表 + RES -2dB/档 + FIR ~0.035dB/码） */
  function sweepDemo() {
    if (sweepDemo._cache) return sweepDemo._cache;
    const scdacGain = { 0: -20, 1: -10.5, 2: -6.0, 3: -3.1 };
    const lpfGain = { 0: -18, 1: -12, 2: -6, 3: 0 };
    const rows = [];
    for (const s of [2, 3])
      for (const l of [2, 3])
        for (const r of [0, 2, 4, 6, 8])
          for (let f = 0x20; f <= 0x60; f += 2) {
            const p = 33.5 + scdacGain[s] + lpfGain[l] - r * 2 + (f - 0x20) * 0.035 +
              (Math.sin(f * 3.7 + r) * 0.08);
            rows.push({ s, l, r, f, power: Math.round(p * 100) / 100, freq: 915.25 });
          }
    sweepDemo._cache = rows;
    return rows;
  }

  /* 暴露 */
  window.__MOCK__ = true;
  window.Mock = {
    routes: routes,
    state: state,
    config: config,
    DEFAULT_CONFIG: DEFAULT_CONFIG,
    regsToValues: regsToValues,
    comboFromValues: comboFromValues,
    buildReport: buildReport,
    pushHistory: pushHistory,
    REGS: REGS
  };
})();
