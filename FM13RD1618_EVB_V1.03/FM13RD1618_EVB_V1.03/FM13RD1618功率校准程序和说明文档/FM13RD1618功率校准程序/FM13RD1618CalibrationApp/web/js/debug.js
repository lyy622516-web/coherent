/* ============================================================
   FM13RD1618 功率校准台 — 手动调试选项卡
   寄存器下拉只提供合法档位，防止非法输入；调整操作记录历史。
   ============================================================ */
(function () {
  "use strict";

  const $ = id => document.getElementById(id);
  const fmtHex32 = v => "0x" + (v >>> 0).toString(16).toUpperCase().padStart(8, "0");

  function setBits32(val, hi, lo, code) {
    const mask = ((1 << (hi - lo + 1)) - 1) << lo;
    return (val & ~mask) | ((code << lo) & mask);
  }

  let currentValues = { scdac: 0, lpf: 0, res: 0, fir: 0x44 };
  const selects = {};

  function optLabel(reg, o) {
    if (reg.key === "fir") {
      return "0x" + o.bits + "  +" + o.gain.toFixed(2) + " dB" + (o.code === 0x44 ? "（推荐）" : "");
    }
    if (reg.key === "res") {
      return o.bits + "h  " + o.desc;
    }
    return o.bits + "b  " + o.desc;
  }

  function renderRegControls() {
    const list = $("regControlList");
    list.innerHTML = "";
    window.Mock.REGS.forEach(reg => {
      const row = document.createElement("div");
      row.className = "reg-ctl-row";

      const info = document.createElement("div");
      info.className = "rc-info";
      info.innerHTML = "<div class='rc-name'>" + reg.name + "</div>" +
        "<div class='rc-addr'>" + "0x" + reg.addr.toString(16).toUpperCase().padStart(4, "0") +
        "  bit[" + reg.hi + ":" + reg.lo + "]  " + reg.label + "</div>";

      const right = document.createElement("div");
      right.className = "rc-right";

      const sel = document.createElement("select");
      sel.className = "rc-select";
      reg.options.forEach(o => {
        const op = document.createElement("option");
        op.value = o.code;
        op.textContent = optLabel(reg, o);
        sel.appendChild(op);
      });
      selects[reg.key] = sel;

      const val = document.createElement("div");
      val.className = "rc-value";
      val.id = "rcVal_" + reg.key;
      val.textContent = "回读 " + fmtHex32(0);
      val.title = "设备回读的 32bit 寄存器值";

      const pend = document.createElement("div");
      pend.className = "rc-value rc-pending";
      pend.id = "rcPend_" + reg.key;
      pend.textContent = "待写入 " + fmtHex32(0);
      pend.title = "按当前下拉选择将要写入的 32bit 寄存器值（读-改-写，尚未写入设备）";

      sel.addEventListener("change", updatePending);

      right.appendChild(sel);
      right.appendChild(pend);
      right.appendChild(val);
      row.appendChild(info);
      row.appendChild(right);
      list.appendChild(row);
    });
  }

  /* 从回读的 32bit 值回填下拉（读回/写入成功后调用），同步刷新回读与待写入显示 */
  function applyValues(values) {
    currentValues = values;
    Object.keys(values).forEach(k => {
      const reg = window.Mock.REGS.find(r => r.key === k);
      if (!reg || !selects[k]) return;
      const code = (values[k] >>> reg.lo) & ((1 << (reg.hi - reg.lo + 1)) - 1);
      selects[k].value = String(code);
      $("rcVal_" + k).textContent = "回读 " + fmtHex32(values[k]);
    });
    updatePending();
  }

  /* 读-改-写：基于回读值只改目标 bit 位，得到将要写入的值（不更新显示） */
  function collectValues() {
    const v = Object.assign({}, currentValues);
    Object.keys(selects).forEach(k => {
      const reg = window.Mock.REGS.find(r => r.key === k);
      const code = parseInt(selects[k].value, 10);
      v[k] = setBits32(v[k], reg.hi, reg.lo, code);
    });
    return v;
  }

  /* 实时刷新"待写入"预览：下拉一变即更新，让不熟悉 bit 位的用户直观看到将写入的寄存器数值 */
  function updatePending() {
    const v = collectValues();
    Object.keys(v).forEach(k => {
      const el = $("rcPend_" + k);
      if (el) el.textContent = "待写入 " + fmtHex32(v[k]);
    });
  }

  /* 取界面当前显示的实测功率（无效返回 null） */
  function currentMeasured() {
    const t = $("debugMeasured").textContent;
    const v = parseFloat(t);
    return (!isNaN(v) && t !== "--") ? v : null;
  }

  /* 记一条调整历史（寄存器值 + 功率），成功后刷新历史表 */
  async function recordHistory(op, measured) {
    const rec = await Api.post("/api/history/record", { op: op, measured: measured });
    if (rec.ok) App.refreshHistory();
  }

  function initDebug() {
    renderRegControls();

    $("btnRegRead").addEventListener("click", async () => {
      const r = await Api.get("/api/registers");
      if (r.ok) {
        applyValues(r.data);
        App.toast("寄存器已读回", "ok");
      }
    });

    $("btnRegWrite").addEventListener("click", async () => {
      const values = collectValues();
      const r = await Api.post("/api/registers/write", { values: values });
      if (!r.ok) { App.toast("写入失败: " + r.error, "err"); return; }
      // 写入成功后立即回读寄存器并显示（registers 是硬件回读的真实值）
      applyValues(r.data.registers);
      const comboDesc = window.Mock.comboFromValues(r.data.registers);
      // 若开场状态，后端已延时测量，直接显示并记历史；否则不测量
      if (r.data.measuredOk) {
        $("debugMeasured").textContent = r.data.measured.toFixed(2);
        await recordHistory("写入 SCDAC=" + comboDesc.scdac + " LPF=" + comboDesc.lpf +
          " RES=" + comboDesc.res + " FIR=0x" + comboDesc.fir.toString(16).toUpperCase(), r.data.measured);
        App.toast("寄存器已写入并回读，实测 " + r.data.measured.toFixed(2) + " dBm", "ok");
      } else {
        App.toast("寄存器已写入并回读（未开场，未测量功率）", "ok");
      }
    });

    // 锁频：手动调试锁定读写器频率并同步功率计测量频率（存为标定值时记录该频率）
    $("btnLockFreq").addEventListener("click", async () => {
      const freqMhz = parseFloat($("debugLockFreq").value);
      if (isNaN(freqMhz) || freqMhz < 840 || freqMhz > 960) {
        App.toast("频率无效（840~960 MHz）", "err");
        return;
      }
      const btn = $("btnLockFreq");
      btn.disabled = true;
      try {
        const r = await Api.post("/api/reader/lockfreq", { freqMhz: freqMhz });
        if (r.ok && r.data && r.data.ok) {
          App.toast("已锁频 " + r.data.freqKhz + " kHz（功率计已切频）", "ok");
        } else {
          App.toast("锁频失败：" + (r.data && r.data.detail ? r.data.detail : "未知错误"), "err");
        }
      } catch (e) {
        App.toast("请求异常：" + e.message, "err");
      } finally {
        btn.disabled = false;
      }
    });

    $("btnCWOn").addEventListener("click", async () => {
      const r = await Api.post("/api/cw/on");
      if (!r.ok) { App.toast(r.error || "开场请求被拒绝", "err"); return; }
      if (r.data && r.data.cwOn === false) {
        App.toast("开场失败：" + (r.data.error || "指令无应答"), "err");
        return;
      }
      if (r.data && r.data.measuredOk && r.data.measured != null) {
        // 开场（协议帧 HOST 0xF000=0x0A）后后端固定延时 150ms 测量：显示功率并记入调整历史
        $("debugMeasured").textContent = r.data.measured.toFixed(2);
        await recordHistory("开场测量", r.data.measured);
        App.toast("CW 已开场，实测 " + r.data.measured.toFixed(2) + " dBm", "warn");
      } else {
        App.toast("CW 已开场（未测得功率）", "warn");
      }
    });
    $("btnCWOff").addEventListener("click", async () => {
      const r = await Api.post("/api/cw/off");
      if (!r.ok) { App.toast(r.error || "关场请求被拒绝", "err"); return; }
      App.toast("CW 已关场", "ok");
    });

    $("btnMeasureOnce").addEventListener("click", async () => {
      const r = await Api.post("/api/meter/measure");
      if (r.ok) {
        $("debugMeasured").textContent = r.data.measured.toFixed(2);
        await recordHistory("单次测量", r.data.measured);
        App.toast("单次测量 " + r.data.measured.toFixed(2) + " dBm", "ok");
      } else {
        App.toast(r.error || "测量失败", "err");
      }
    });

    // 一键存为标定值：当前寄存器值 + 锁频频率 + 当前实测功率 → ini 基准种子
    // （功率随种子保存，用于校准锚点 ±容差 发射异常判断；未测得功率时种子无参考功率）
    $("btnRestoreBase").addEventListener("click", async () => {
      const btn = $("btnRestoreBase");
      btn.disabled = true;
      try {
        const r = await Api.post("/api/registers/restore");
        if (r.ok && r.data && r.data.ok) {
          App.toast("寄存器非控制位已恢复（" + (r.data.desc || "") + "）", "ok");
          if (r.data.after) applyValues(r.data.after);
        } else {
          App.toast("恢复失败：" + (r.data && r.data.error ? r.data.error : "未知错误"), "err");
        }
      } catch (e) {
        App.toast("恢复异常：" + e.message, "err");
      } finally { btn.disabled = false; }
    });

    $("btnSaveSeed").addEventListener("click", async () => {
      const measured = currentMeasured();
      const btn = $("btnSaveSeed");
      btn.disabled = true;
      try {
        const r = await Api.post("/api/registers/save-seed", { measured: measured });
        if (r.ok && r.data && r.data.ok) {
          const d = r.data;
          App.toast("已存为标定值：" + d.desc, "ok");
          // 同步刷新配置页的种子显示（若用户切到配置页能看到新值）
          if (window.App && App.refreshConfigUI) App.refreshConfigUI();
        } else {
          App.toast("存为标定值失败：" + (r.data && r.data.error ? r.data.error : "未知错误"), "err");
        }
      } catch (e) {
        App.toast("请求异常：" + e.message, "err");
      } finally {
        btn.disabled = false;
      }
    });

    // 初始读回一次，回填下拉；锁频输入框默认取第一个频率点
    Api.get("/api/registers").then(r => { if (r.ok) applyValues(r.data); });
    Api.get("/api/config").then(r => {
      if (r.ok && r.data && r.data.freqPoints && r.data.freqPoints.length)
        $("debugLockFreq").value = r.data.freqPoints[0];
    });
  }

  document.addEventListener("DOMContentLoaded", initDebug);
})();
