/* ============================================================
   FM13RD1618 功率校准台 — 配置选项卡
   分组表单 + 校验 + 设备发现 + 保存到 ini（原型为 Mock 存储）
   ============================================================ */
(function () {
  "use strict";

  const $ = id => document.getElementById(id);
  const isHex = s => /^0x[0-9a-fA-F]+$/.test(s.trim()) || /^[0-9]+$/.test(s.trim());
  const parseHex = s => parseInt(s.trim(), 16);
  const parseHexOrDec = s => {
    s = String(s || "").trim();
    if (/^0x[0-9a-fA-F]+$/.test(s)) return parseInt(s, 16);
    if (/^[0-9]+$/.test(s)) return parseInt(s, 10);
    return NaN;
  };
  let seedFreqKhz = 0; // 后端返回的种子锁频频率（配置页不可编辑，保存时原样回传以免被清零）
  let seedPower = 0;   // 后端返回的种子参考功率（同上）
  let seedBase = { scdac: 0, lpf: 0, res: 0 }; // 加载时的完整 32bit 种子值：改档位时以此为基底保留非控制位
  const setBits32 = (base, hi, lo, code) => {
    const mask = ((1 << (hi - lo + 1)) - 1) << lo;
    return ((base & ~mask) | ((code << lo) & mask)) >>> 0;
  };
  let cfgReaderCom = ""; // 配置中的串口号（选项列表填充后重新选中用）

  function fillSeedSelects() {
    const s = $("cfgSeedSCDAC"), l = $("cfgSeedLPF"), r = $("cfgSeedRES");
    [s, l].forEach(sel => {
      sel.innerHTML = "";
      for (let i = 0; i < 4; i++) {
        const op = document.createElement("option");
        op.value = i; op.textContent = i + "（" + ["00", "01", "10", "11"][i] + "b）";
        sel.appendChild(op);
      }
    });
    r.innerHTML = "";
    for (let i = 0; i <= 15; i++) {
      const op = document.createElement("option");
      op.value = i; op.textContent = i + "h（-" + (i * 2) + " dB）";
      r.appendChild(op);
    }
  }

  function fillComs(coms) {
    ["cfgReaderCom"].forEach(id => {
      const sel = $(id);
      const cur = sel.value;
      sel.innerHTML = "";
      coms.forEach(c => {
        const op = document.createElement("option");
        op.value = c.name;
        op.textContent = c.name + " · " + (c.desc || "");
        sel.appendChild(op);
      });
      if (cur) sel.value = cur;
    });
  }

  /* 验证天线通道下拉（0~15，HOST 0x0113） */
  function fillCtAnt() {
    const sel = $("cfgCtAnt");
    if (!sel || sel.options.length) return;
    for (let i = 0; i <= 15; i++) {
      const op = document.createElement("option");
      op.value = i; op.textContent = i === 0 ? "通道 0（默认）" : "通道 " + i;
      sel.appendChild(op);
    }
  }

  /* 十六进制文本框输入约束：只允许 0-9 a-f A-F x 前缀（粘贴/键入均过滤） */
  function bindHexInput(id) {
    const el = $(id);
    if (!el) return;
    el.addEventListener("input", () => {
      const clean = el.value.replace(/[^0-9a-fA-FxX]/g, "");
      if (clean !== el.value) el.value = clean;
      el.classList.remove("invalid");
    });
  }

  const hex32 = v => "0x" + ((v || 0) >>> 0).toString(16).toUpperCase().padStart(8, "0");

  /* 仪器均走 USB/VISA：地址/发现对全部真实类型开放，仅模拟器禁用 */
  function updateMeterFields() {
    const t = $("cfgMeterType").value.trim().toUpperCase();
    const isSim = t === "SIM" || t === "模拟器";
    $("cfgVisaAddr").disabled = isSim;
    $("btnDiscoverMeter").disabled = isSim;
  }

  async function loadConfig() {
    // 等待 Api 模式判定完成：否则会在探测结束前拿到 mock 默认数据渲染（表现为"未找到 ini"+默认表单）
    if (Api.ready) await Api.ready;
    const r = await Api.get("/api/config");
    if (!r.ok) return;
    const c = r.data;
    // ini 加载状态提示
    const iniHint = $("cfgIniState");
    if (iniHint) {
      iniHint.textContent = c.iniExists
        ? "✓ 已加载配置：" + (c.iniPath || "程序目录 FM13RD1618Calibration.ini")
        : "⚠ 未找到 ini 文件，当前使用默认参数；程序查找路径：" + (c.iniPath || "程序目录 FM13RD1618Calibration.ini") + "（保存配置后将自动生成）";
      iniHint.className = "test-result " + (c.iniExists ? "ok" : "warn");
    }
    $("cfgFreqPoints").value = c.freqPoints.join(";");
    $("cfgPwrMin").value = c.pwrMin;
    $("cfgPwrMax").value = c.pwrMax;
    // 功率步进固定 1 dB（已移除 PwrStep 配置）；基线偏移 K：校准逼近目标 = 档位 + K
    $("cfgPowerOffset").value = c.powerOffsetDb != null ? c.powerOffsetDb : 0;
    $("cfgErrMax").value = c.errMax;
    $("cfgErrMin").value = c.errMin;
    $("cfgCwSettleMs").value = c.cwSettleMs;
    $("cfgCoolDownMs").value = c.coolDownMs;
    $("cfgMaxIter").value = c.maxIterations;
    // 表驱动校准算法参数（FirCenter 十六进制显示）
    $("cfgFirCenter").value = "0x" + (c.firCenter != null ? c.firCenter : 0x44).toString(16).toUpperCase().padStart(2, "0");
    $("cfgFirRadius").value = c.firRadius != null ? c.firRadius : 16;
    $("cfgFirFineRounds").value = c.firFineRounds != null ? c.firFineRounds : 3;
    $("cfgGearTries").value = c.gearTries != null ? c.gearTries : 4;
    $("cfgAnchorEnable").checked = c.anchorEnable !== false;
    $("cfgRtCompEnable").checked = c.rtCompEnable !== false;
    $("cfgAnchorWarn").value = c.anchorShapeWarnDb != null ? c.anchorShapeWarnDb : 0.5;
    $("cfgHighPwrDbm").value = c.highPwrDbm != null ? c.highPwrDbm : 30;
    $("cfgHighPwrFactor").value = c.highPwrFactor != null ? c.highPwrFactor : 2;
    // 校准提速（种子表 / 增量写寄存器）
    $("cfgSeedTableEnable").checked = !(c.seedTable && c.seedTable.enable === false);
    $("cfgSeedTablePath").value = (c.seedTable && c.seedTable.path) || "";
    $("cfgDeltaRegWrite").checked = c.deltaRegWrite === true;
    $("cfgSeedTol").value = c.seedCheckTolDb;
    // seed 后端统一存 32bit 寄存器原始值；下拉为档位码，按 bit 位转换回填；完整值存 seedBase 作改档基底
    seedFreqKhz = c.seed.freqKhz || 0;
    seedPower = (c.seed.power != null) ? c.seed.power : 0;
    seedBase = { scdac: c.seed.scdac >>> 0, lpf: c.seed.lpf >>> 0, res: c.seed.res >>> 0 };
    $("cfgSeedSCDAC").value = String((c.seed.scdac >>> 8) & 0x3);
    $("cfgSeedLPF").value = String((c.seed.lpf >>> 4) & 0x3);
    $("cfgSeedRES").value = String((c.seed.res >>> 4) & 0xF);
    $("cfgSeedFIR").value = "0x" + c.seed.fir.toString(16).toUpperCase();
    // 种子锁频/参考功率只读展示（由手动调试「存为标定值」维护）
    $("cfgSeedInfo").value = (seedFreqKhz > 0 ? (seedFreqKhz / 1000).toFixed(3) + " MHz" : "未保存")
      + "  /  " + (seedPower > 0 ? seedPower + " dBm" : "无");
    // 寄存器非控制位安全基底（4 个完整 32bit 值）
    const rst = c.restore || {};
    $("cfgRestoreC44").value = hex32(rst.c44);
    $("cfgRestoreC45").value = hex32(rst.c45);
    $("cfgRestoreC46").value = hex32(rst.c46);
    $("cfgRestoreD44").value = hex32(rst.d44);
    $("cfgReaderCom").value = c.reader.com;
    cfgReaderCom = c.reader.com || "";
    $("cfgReaderBaud").value = String(c.reader.baud);
    $("cfgMeterEnable").checked = c.meter.enable !== false;
    $("cfgMeterType").value = c.meter.type;
    $("cfgVisaAddr").value = c.meter.visaAddr || "";
    $("cfgLineLoss").value = c.meter.lineLoss;
    $("cfgSaSpan").value = c.meter.saSpan != null ? c.meter.saSpan : 1000000;
    $("cfgSaRbw").value = c.meter.saRbw != null ? c.meter.saRbw : 30000;
    $("cfgSaAttAuto").checked = c.meter.saAttAuto !== false;
    $("cfgSaRlev").value = c.meter.saRlev != null ? c.meter.saRlev : 4;
    $("cfgSaScale").value = c.meter.saScale != null ? c.meter.saScale : 5;
    $("cfgViewMode").checked = c.meter.viewMode !== false;
    updateMeterFields();
    const ct = c.calibTest || {};
    $("cfgCtEnable").checked = ct.enable !== false;
    $("cfgCtAgain").checked = ct.calibAgain === true;
    $("cfgCtCountMax").value = ct.calibCountMax != null ? ct.calibCountMax : 3;
    $("cfgCtErrMax").value = ct.errMax != null ? ct.errMax : 0.7;
    $("cfgCtErrMin").value = ct.errMin != null ? ct.errMin : -0.1;
    $("cfgCtResetWait").value = ct.resetWaitMs != null ? ct.resetWaitMs : 1500;
    $("cfgCtAnt").value = String(Math.max(0, Math.min(15, (ct.antChannel != null ? ct.antChannel : 0) | 0)));
    $("cfgCtTolM").value = ct.firTuneTolDb != null ? ct.firTuneTolDb : 1.5;
    $("cfgGainSCDAC").value = c.gain.scdac;
    $("cfgGainLPF").value = c.gain.lpf;
    $("cfgGainRESStep").value = c.gain.resStepDb;
    $("cfgFIRDefault").value = c.gain.firDefault;
    $("cfgFirMin").value = "0x" + (c.gain.firMin != null ? c.gain.firMin : 0x20).toString(16).toUpperCase();
    $("cfgFirMax").value = "0x" + (c.gain.firMax != null ? c.gain.firMax : 0x60).toString(16).toUpperCase();
    $("cfgOEMSave").checked = c.oem.saveEnable;
    $("cfgOEMBase").value = "0x" + c.oem.baseAddr.toString(16).toUpperCase();
    $("cfgOEMStep").value = c.oem.addrStep;
    $("cfgOEMFields").value = c.oem.fields;
    $("cfgSimpleMode").checked = c.simpleMode;
    $("cfgShowScanTab").checked = !!(c.ui && c.ui.showScanTab);
  }

  function collectConfig() {
    const intOr = (id, def) => { const v = parseInt($(id).value, 10); return isNaN(v) ? def : v; };
    const numOr = (id, def) => { const v = parseFloat($(id).value); return isNaN(v) ? def : v; };
    return {
      freqPoints: $("cfgFreqPoints").value.split(/[;；,，\s]+/).filter(Boolean).map(parseFloat),
      pwrMin: parseFloat($("cfgPwrMin").value),
      pwrMax: parseFloat($("cfgPwrMax").value),
      powerOffsetDb: parseFloat($("cfgPowerOffset").value) || 0,
      errMax: parseFloat($("cfgErrMax").value),
      errMin: parseFloat($("cfgErrMin").value),
      cwSettleMs: parseInt($("cfgCwSettleMs").value, 10),
      coolDownMs: parseInt($("cfgCoolDownMs").value, 10),
      maxIterations: parseInt($("cfgMaxIter").value, 10),
      // 表驱动校准算法参数（FirCenter 兼容 0x__/十进制）
      firCenter: (() => { const v = parseHexOrDec($("cfgFirCenter").value); return isNaN(v) ? 0x44 : v; })(),
      firRadius: intOr("cfgFirRadius", 16),
      firFineRounds: intOr("cfgFirFineRounds", 3),
      gearTries: intOr("cfgGearTries", 4),
      anchorEnable: $("cfgAnchorEnable").checked,
      rtCompEnable: $("cfgRtCompEnable").checked,
      anchorShapeWarnDb: parseFloat($("cfgAnchorWarn").value) || 0.5,
      highPwrDbm: parseFloat($("cfgHighPwrDbm").value) || 0,
      highPwrFactor: parseFloat($("cfgHighPwrFactor").value) || 2,
      seedCheckTolDb: parseFloat($("cfgSeedTol").value),
      // 校准提速
      seedTable: { enable: $("cfgSeedTableEnable").checked, path: $("cfgSeedTablePath").value.trim() },
      deltaRegWrite: $("cfgDeltaRegWrite").checked,
      seed: {
        // 档位码 → 完整 32bit 寄存器值：以加载时的原始值为基底 SetBits，只改控制位（SCDAC bit[9:8]、
        // LPF bit[5:4]、RES bit[7:4]），其余位原样保留；FIR 值本身即控制位（bit[6:0]）
        scdac: setBits32(seedBase.scdac, 9, 8, parseInt($("cfgSeedSCDAC").value, 10)),
        lpf: setBits32(seedBase.lpf, 5, 4, parseInt($("cfgSeedLPF").value, 10)),
        res: setBits32(seedBase.res, 7, 4, parseInt($("cfgSeedRES").value, 10)),
        fir: isHex($("cfgSeedFIR").value) ? parseHex($("cfgSeedFIR").value) : parseInt($("cfgSeedFIR").value, 10),
        freqKhz: seedFreqKhz,
        power: seedPower
      },
      // 寄存器非控制位安全基底（完整 32bit，十六进制输入）
      restore: {
        c44: parseHexOrDec($("cfgRestoreC44").value), c45: parseHexOrDec($("cfgRestoreC45").value),
        c46: parseHexOrDec($("cfgRestoreC46").value), d44: parseHexOrDec($("cfgRestoreD44").value)
      },
      reader: { com: $("cfgReaderCom").value, baud: parseInt($("cfgReaderBaud").value, 10) },
      meter: {
        enable: $("cfgMeterEnable").checked,
        type: $("cfgMeterType").value,
        visaAddr: $("cfgVisaAddr").value.trim(),
        lineLoss: parseFloat($("cfgLineLoss").value),
        saSpan: parseFloat($("cfgSaSpan").value) || 1000000,
        saRbw: parseFloat($("cfgSaRbw").value) || 0,
        saAttAuto: $("cfgSaAttAuto").checked,
        saRlev: parseFloat($("cfgSaRlev").value) || 0,
        saScale: parseFloat($("cfgSaScale").value) || 0,
        viewMode: $("cfgViewMode").checked
      },
      calibTest: {
        enable: $("cfgCtEnable").checked,
        calibAgain: $("cfgCtAgain").checked,
        calibCountMax: intOr("cfgCtCountMax", 3),
        errMax: parseFloat($("cfgCtErrMax").value),
        errMin: parseFloat($("cfgCtErrMin").value),
        resetWaitMs: intOr("cfgCtResetWait", 1500),
        antChannel: intOr("cfgCtAnt", 0),
        firTuneTolDb: parseFloat($("cfgCtTolM").value) || 1.5
      },
      gain: {
        scdac: $("cfgGainSCDAC").value,
        lpf: $("cfgGainLPF").value,
        resStepDb: parseFloat($("cfgGainRESStep").value),
        firDefault: $("cfgFIRDefault").value,
        firMin: isHex($("cfgFirMin").value) ? parseHex($("cfgFirMin").value) : 0x20,
        firMax: isHex($("cfgFirMax").value) ? parseHex($("cfgFirMax").value) : 0x60
      },
      oem: {
        saveEnable: $("cfgOEMSave").checked,
        baseAddr: isHex($("cfgOEMBase").value) ? parseHex($("cfgOEMBase").value) : parseInt($("cfgOEMBase").value, 10),
        addrStep: parseInt($("cfgOEMStep").value, 10),
        fields: $("cfgOEMFields").value
      },
      simpleMode: $("cfgSimpleMode").checked,
      ui: { showScanTab: $("cfgShowScanTab").checked }
    };
  }

  /* 校验：返回错误列表，并把不通过的输入框标红（保存被拦截的直观原因） */
  function validate(c) {
    clearInvalidMarks();
    const errs = [], bad = id => { const el = $(id); if (el) el.classList.add("invalid"); };
    if (!c.freqPoints.length) { errs.push("频率点列表不能为空"); bad("cfgFreqPoints"); }
    c.freqPoints.forEach(f => { if (isNaN(f) || f < 840 || f > 960) { errs.push("频率点 " + f + " 超出合理范围（840~960 MHz）"); bad("cfgFreqPoints"); } });
    if (isNaN(c.pwrMin) || isNaN(c.pwrMax) || c.pwrMin >= c.pwrMax) { errs.push("功率范围无效（下限须小于上限）"); bad("cfgPwrMin"); bad("cfgPwrMax"); }
    else {
      if (c.pwrMax > 36 || c.pwrMin < 0) { errs.push("功率范围须在 0~36 dBm 内"); bad("cfgPwrMin"); bad("cfgPwrMax"); }
      if (!Number.isInteger(c.pwrMin) || !Number.isInteger(c.pwrMax)) { errs.push("功率上下限须为整数档（步进固定 1 dB）"); bad("cfgPwrMin"); bad("cfgPwrMax"); }
    }
    if (isNaN(c.errMax) || isNaN(c.errMin)) { errs.push("误差上下限无效"); bad("cfgErrMax"); bad("cfgErrMin"); }
    else if (c.errMin >= c.errMax) {
      errs.push("误差下限必须小于误差上限（典型：下限 0 / 上限 +0.5 表示期望发射功率偏高；也可 -0.5/+0.5 对称）");
      bad("cfgErrMax"); bad("cfgErrMin");
    }
    if (isNaN(c.cwSettleMs) || c.cwSettleMs < 0) { errs.push("CW 开场后等待时间无效"); bad("cfgCwSettleMs"); }
    if (isNaN(c.coolDownMs) || c.coolDownMs < 0) { errs.push("冷却时间无效"); bad("cfgCoolDownMs"); }
    if (isNaN(c.maxIterations) || c.maxIterations < 1 || c.maxIterations > 20) { errs.push("最大迭代次数须在 1~20 之间"); bad("cfgMaxIter"); }
    if (isNaN(c.seedCheckTolDb) || c.seedCheckTolDb <= 0 || c.seedCheckTolDb > 20) { errs.push("锚点功率容差须在 0~20 dB 内且大于 0"); bad("cfgSeedTol"); }
    if (isNaN(c.firCenter) || c.firCenter < 0 || c.firCenter > 0x7F) { errs.push("FIR 搜索中心无效（0x00~0x7F）"); bad("cfgFirCenter"); }
    if (isNaN(c.firRadius) || c.firRadius < 1 || c.firRadius > 63) { errs.push("FIR 搜索半径须在 1~63 码内"); bad("cfgFirRadius"); }
    if (isNaN(c.firFineRounds) || c.firFineRounds < 0 || c.firFineRounds > 9) { errs.push("FIR 精调轮数须在 0~9 之间"); bad("cfgFirFineRounds"); }
    if (isNaN(c.gearTries) || c.gearTries < 0 || c.gearTries > 10) { errs.push("换档重试次数须在 0~10 之间"); bad("cfgGearTries"); }
    if (isNaN(c.anchorShapeWarnDb) || c.anchorShapeWarnDb <= 0) { errs.push("锚定形状告警阈值无效"); bad("cfgAnchorWarn"); }
    if (isNaN(c.highPwrDbm) || c.highPwrDbm < 0 || c.highPwrDbm > 36) { errs.push("大功率冷却阈值无效（0~36 dBm）"); bad("cfgHighPwrDbm"); }
    if (isNaN(c.highPwrFactor) || c.highPwrFactor < 1 || c.highPwrFactor > 5) { errs.push("大功率冷却倍率须在 1~5 之间"); bad("cfgHighPwrFactor"); }
    // 安全基底：4 个完整 32bit 十六进制值
    [["cfgRestoreC44", c.restore.c44], ["cfgRestoreC45", c.restore.c45], ["cfgRestoreC46", c.restore.c46], ["cfgRestoreD44", c.restore.d44]].forEach(([id, v]) => {
      if (isNaN(v) || v < 0 || v > 0xFFFFFFFF) { errs.push("安全基底 " + id.replace("cfgRestore", "Restore") + " 须为 0x 开头的 8 位十六进制"); bad(id); }
    });
    if (isNaN(c.seed.fir) || c.seed.fir < 0 || c.seed.fir > 127) { errs.push("基准种子 TX_FIR 须在 0~127（0x00~0x7F）范围内"); bad("cfgSeedFIR"); }
    if (!isHex($("cfgSeedFIR").value)) { errs.push("基准种子 TX_FIR 格式无效（须为 0x 十六进制）"); bad("cfgSeedFIR"); }
    if (isNaN(c.reader.baud) || [115200, 230400, 460800].indexOf(c.reader.baud) < 0) { errs.push("读写器波特率无效（115200/230400/460800）"); bad("cfgReaderBaud"); }
    if (isNaN(c.meter.lineLoss)) { errs.push("线损补偿无效（数值）"); bad("cfgLineLoss"); }
    if (isNaN(c.meter.saSpan) || c.meter.saSpan <= 0) { errs.push("频谱仪扫宽无效（须 > 0 Hz）"); bad("cfgSaSpan"); }
    if (isNaN(c.meter.saRbw) || c.meter.saRbw < 0) { errs.push("频谱仪 RBW 无效"); bad("cfgSaRbw"); }
    if (!isHex($("cfgOEMBase").value)) { errs.push("OEM 基地址格式无效（须为 0x 十六进制）"); bad("cfgOEMBase"); }
    if (isNaN(c.oem.addrStep) || c.oem.addrStep < 1 || c.oem.addrStep > 64) { errs.push("OEM 每档地址步进须在 1~64 字节内"); bad("cfgOEMStep"); }
    const fieldsOk = /^\s*(0x[0-9a-fA-F]{1,4}\s*,\s*){3}0x[0-9a-fA-F]{1,4}\s*$/.test($("cfgOEMFields").value);
    if (!fieldsOk) { errs.push("OEM 字段顺序须为 4 个 0x 十六进制地址（逗号分隔），如 0x0C44,0x0D44,0x0C46,0x0C45"); bad("cfgOEMFields"); }
    if (isNaN(c.gain.resStepDb) || c.gain.resStepDb <= 0) { errs.push("RES ATT 步进无效"); bad("cfgGainRESStep"); }
    if (isNaN(c.gain.firMin) || isNaN(c.gain.firMax) || c.gain.firMin < 0 || c.gain.firMax > 127 || c.gain.firMin >= c.gain.firMax) {
      errs.push("TX_FIR 窗口无效（须 0x00~0x7F 且 下限<上限，默认 0x20~0x60）"); bad("cfgFirMin"); bad("cfgFirMax");
    }
    const ctHalf = Math.max(Math.abs(isNaN(c.calibTest.errMin) ? 0 : c.calibTest.errMin), Math.abs(isNaN(c.calibTest.errMax) ? 0 : c.calibTest.errMax));
    if (isNaN(c.calibTest.errMax) || isNaN(c.calibTest.errMin) || c.calibTest.errMin >= c.calibTest.errMax) {
      errs.push("验证误差上下限无效（下限须小于上限）"); bad("cfgCtErrMax"); bad("cfgCtErrMin");
    } else if (!isNaN(c.calibTest.firTuneTolDb) && c.calibTest.firTuneTolDb <= ctHalf) {
      errs.push("重校准容忍度 M (" + c.calibTest.firTuneTolDb + ") 须大于验证误差带半宽 " + ctHalf + " dB，否则「M 内微调」触发区间为空"); bad("cfgCtTolM");
    }
    if (isNaN(c.calibTest.resetWaitMs) || c.calibTest.resetWaitMs < 300) { errs.push("重校准后复位等待须 ≥ 300 ms（复位生效需要时间）"); bad("cfgCtResetWait"); }
    return errs;
  }

  function clearInvalidMarks() {
    document.querySelectorAll("#tab-config .invalid").forEach(el => el.classList.remove("invalid"));
  }

  async function save() {
    const c = collectConfig();
    const errs = validate(c);
    const msg = $("configMsg");
    if (errs.length) {
      msg.textContent = "✗ " + errs.join("；");
      msg.style.color = "var(--fail)";
      App.toast("配置校验失败：" + errs[0], "err");
      return;
    }
    // 防呆：校准/验证/遍历运行中保存会实时影响进行中的流程，须二次确认
    try {
      const pr = await Api.get("/api/calibration/progress");
      const sr = await Api.get("/api/sweep/status");
      const busy = (pr.ok && pr.data && pr.data.running) || (sr.ok && sr.data && sr.data.running) ||
        (pr.ok && pr.data && pr.data.calibTestRunning);
      if (busy && !confirm("校准/验证/遍历正在运行，保存配置会实时改变进行中的流程（测量时序、误差带、功率范围等）。\n确定要保存吗？")) {
        msg.textContent = "已取消保存（后台流程运行中）";
        msg.style.color = "var(--warn)";
        return;
      }
    } catch (e) { /* 状态获取失败不阻断保存 */ }
    let r;
    try { r = await Api.post("/api/config", c); }
    catch (e) {
      msg.textContent = "✗ 保存请求异常: " + e.message;
      msg.style.color = "var(--fail)";
      App.toast("保存请求异常：" + e.message, "err");
      return;
    }
    if (r.ok) {
      msg.textContent = "✓ 配置已保存到 ini";
      msg.style.color = "var(--ok)";
      App.toast("配置已保存", "ok");
      App.refreshConfigUI();
    } else {
      msg.textContent = "✗ 保存失败: " + (r.error || "后端拒绝（code " + (r.code || "?") + "）");
      msg.style.color = "var(--fail)";
      App.toast("保存失败：" + (r.error || "未知错误"), "err");
    }
  }

  async function resetDefaults() {
    // 走后端 /api/config/reset：由后端默认值生成并落盘 ini
    // （不能直接 POST Mock.DEFAULT_CONFIG——它缺少 restore/seedTable 等后端必填字段，真实模式会保存失败）
    const r = await Api.post("/api/config/reset");
    if (r.ok) {
      await loadConfig();
      App.toast("已恢复默认配置", "ok");
      App.refreshConfigUI();
    } else {
      App.toast("恢复默认配置失败: " + (r.error || "未知错误"), "err");
    }
  }

  async function discoverMeter() {
    const r = await Api.get("/api/discover/meter");
    if (!r.ok || !r.data.length) { App.toast("未发现功率计设备", "warn"); return; }
    const box = $("meterDiscoverBox");
    box.innerHTML = "";
    r.data.forEach(d => {
      const el = document.createElement("div");
      el.className = "freq-item";
      el.textContent = d.name + "  ·  " + d.address;
      el.addEventListener("click", () => {
        $("cfgVisaAddr").value = d.address;
        box.innerHTML = "<span class='hint' style='color:var(--ok)'>已选：</span>" + d.address;
        App.toast("VISA 地址已填入", "ok");
      });
      box.appendChild(el);
    });
  }

  /* 配置立即生效：控件变更即防抖应用到运行配置 */
  let applyTimer = null;
  let applySeq = 0;
  function scheduleApply() {
    clearTimeout(applyTimer);
    applyTimer = setTimeout(async () => {
      const c = collectConfig();
      const errs = validate(c);
      const msg = $("configMsg");
      if (errs.length) {
        msg.textContent = "✗ 未应用（校验失败）: " + errs[0];
        msg.style.color = "var(--fail)";
        return;   // 校验不通过的配置绝不下发，运行配置保持上一个合法值
      }
      const seq = ++applySeq;
      try {
        const r = await Api.post("/api/config", c);
        if (seq !== applySeq) return;   // 已有更新的修改在途，丢弃旧回包
        if (r.ok) {
          msg.textContent = "✓ 配置已应用（保存按钮可持久化为 ini）";
          msg.style.color = "var(--ok)";
          App.refreshConfigUI();
        } else {
          msg.textContent = "✗ 应用失败: " + (r.error || "后端拒绝");
          msg.style.color = "var(--fail)";
        }
      } catch (e) {
        msg.textContent = "✗ 应用请求异常: " + e.message;
        msg.style.color = "var(--fail)";
      }
    }, 300);
  }

  function initConfig() {
    fillSeedSelects();
    fillCtAnt();
    loadConfig().then(() => {
      // 加载后填充串口（保持当前选择），并按配置重新选中（选项列表填充前赋值可能未生效）
      Api.get("/api/coms").then(r => {
        if (r.ok) {
          fillComs(r.data);
          if (cfgReaderCom) $("cfgReaderCom").value = cfgReaderCom;
        }
      });
    });
    // 十六进制输入框：键入/粘贴即时过滤非法字符
    ["cfgFirCenter", "cfgSeedFIR", "cfgRestoreC44", "cfgRestoreC45", "cfgRestoreC46", "cfgRestoreD44",
      "cfgFirMin", "cfgFirMax", "cfgFIRDefault", "cfgOEMBase"].forEach(bindHexInput);
    // 修改后立即清除该输入框的校验标红（用户知道要改哪里了）
    document.querySelectorAll("#tab-config input, #tab-config select").forEach(el => {
      el.addEventListener("input", () => el.classList.remove("invalid"));
    });
    // 立即生效：所有表单控件变更即应用（防抖）
    document.querySelectorAll("#tab-config input, #tab-config select").forEach(el => {
      el.addEventListener("change", scheduleApply);
      if (el.type === "text" || el.type === "number") el.addEventListener("input", scheduleApply);
    });
    $("btnConfigSave").addEventListener("click", save);
    $("btnConfigReset").addEventListener("click", resetDefaults);
    $("btnDiscoverMeter").addEventListener("click", discoverMeter);
    /* 配置页通信测试（选择串口/设备后直接测试） */
    $("btnTestReaderCfg").addEventListener("click", () => runCfgTest("btnTestReaderCfg", "testReaderCfgResult", "/api/test/reader"));
    $("btnTestMeterCfg").addEventListener("click", () => runCfgTest("btnTestMeterCfg", "testMeterCfgResult", "/api/test/meter"));
    $("btnRefreshComs").addEventListener("click", async () => {
      const r = await Api.get("/api/coms");
      if (r.ok) {
        fillComs(r.data);
        // 当前选择为空或已不在列表时，自动选中第一个可用串口
        const sel = $("cfgReaderCom");
        if (!sel.value || !r.data.some(c => c.name === sel.value)) {
          if (r.data.length) sel.value = r.data[0].name;
          App.toast("已自动选择 " + sel.value, "ok");
        } else {
          App.toast("串口列表已刷新，当前保持 " + sel.value, "ok");
        }
      } else {
        App.toast("串口枚举失败", "err");
      }
    });
    // 手动导入 ini 文件（兜底：自动检测失效时用）
    $("btnImportIni").addEventListener("click", () => $("cfgIniFile").click());
    $("cfgIniFile").addEventListener("change", async (e) => {
      const file = e.target.files && e.target.files[0];
      if (!file) return;
      try {
        const text = await file.text();
        const r = await Api.post("/api/ini/import", { content: text });
        if (r.ok && r.data.ok) {
          App.toast("ini 已导入（" + (r.data.path || "") + "）", "ok");
          await loadConfig();        // 重新加载配置回填表单
          App.refreshConfigUI();     // 刷新概览
        } else {
          App.toast("导入失败：" + (r.data && r.data.error ? r.data.error : "未知错误"), "err");
        }
      } catch (err) {
        App.toast("读取文件失败：" + err.message, "err");
      }
      e.target.value = ""; // 允许重复选同一文件
    });
    // 类型切换联动：字段启停 + 重启生效提示（仪器类型仅在程序启动时读取）
    $("cfgMeterType").addEventListener("change", () => {
      updateMeterFields();
      App.toast("仪器类型已写入配置，重启程序后生效", "warn");
    });
  }

  /* ---------------- 配置页通信测试 ---------------- */
  /* 配置页通信测试：就地显示结果 */
  async function runCfgTest(btnId, resId, url) {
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

  document.addEventListener("DOMContentLoaded", initConfig);
})();
