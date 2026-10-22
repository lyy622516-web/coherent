/* ============================================================
   FM13RD1618 功率校准台 — echarts 封装（双主题 + 三组图）
   ============================================================ */
(function () {
  "use strict";

  const PALETTE = {
    dark: {
      text: "#8fa3ba", line: "#24303f", split: "#1c2734",
      target: "#5f7187", meas: "#4cc2ff", err: "#d29922", pass: "#2ea043", fail: "#f85149"
    },
    light: {
      text: "#5b6b7e", line: "#d3dce7", split: "#e3eaf2",
      target: "#8a99ab", meas: "#0f7fd6", err: "#9a6700", pass: "#1a7f37", fail: "#cf222e"
    }
  };

  let currentTheme = "dark";
  const charts = {};

  function themeOf() {
    return PALETTE[currentTheme];
  }

  function ensure(el) {
    if (!charts[el.id]) charts[el.id] = echarts.init(el);
    return charts[el.id];
  }

  function baseOpt() {
    const t = themeOf();
    return {
      backgroundColor: "transparent",
      textStyle: { color: t.text, fontSize: 11 },
      grid: { left: 52, right: 18, top: 28, bottom: 30 },
      tooltip: { trigger: "axis", backgroundColor: "rgba(16,22,30,0.92)", borderColor: t.line, textStyle: { color: "#dbe4f0", fontSize: 11 } },
      legend: { textStyle: { color: t.text, fontSize: 11 }, top: 2 },
      xAxis: { type: "category", axisLine: { lineStyle: { color: t.line } }, axisLabel: { color: t.text }, splitLine: { show: false } },
      yAxis: { type: "value", axisLine: { show: false }, axisLabel: { color: t.text }, splitLine: { lineStyle: { color: t.split } } }
    };
  }

  /* ① 输出功率实时曲线：目标 vs 实测 */
  function renderPowerTrend(el, points) {
    const t = themeOf();
    const opt = baseOpt();
    opt.title = { text: "", left: 8, top: 4 };
    opt.tooltip.formatter = function (ps) {
      const p = ps[0];
      return "功率点 " + p.dataIndex + "<br/>目标: <b>" + ps[0].value + "</b> dBm<br/>实测: <b>" + (ps[1] ? ps[1].value : "-") + "</b> dBm";
    };
    opt.xAxis.name = "功率点序号";
    opt.xAxis.data = points.map((_, i) => String(i + 1));
    opt.yAxis.name = "dBm";
    opt.yAxis.scale = true;
    opt.series = [
      { name: "目标", type: "line", data: points.map(p => p.target), showSymbol: false, lineStyle: { width: 1.5, color: t.target }, itemStyle: { color: t.target } },
      { name: "实测", type: "line", data: points.map(p => p.measured), showSymbol: true, symbolSize: 5, lineStyle: { width: 2, color: t.meas }, itemStyle: { color: t.meas } }
    ];
    ensure(el).setOption(opt, true);
  }

  /* ② 校准结果柱状图：每点误差，tooltip 显示该点 4 个寄存器值 */
  function renderCalibBars(el, points) {
    const t = themeOf();
    const opt = baseOpt();
    opt.tooltip.trigger = "item";
    opt.tooltip.formatter = function (p) {
      const pt = points[p.dataIndex];
      const hx = v => v != null ? "0x" + v.toString(16).toUpperCase().padStart(8, "0") : "--";
      const regs = [
        ["SCDAC", "0x0C44", hx(pt.scdac)],
        ["LPF", "0x0C45", hx(pt.lpf)],
        ["RES ATT", "0x0C46", hx(pt.res)],
        ["TX_FIR", "0x0D44", hx(pt.fir)]
      ];
      const regText = pt.scdac != null
        ? regs.map(r => r[0] + " <span style='color:#8fa0ba'>" + r[1] + "</span> = <b>" + r[2] + "</b>").join("<br/>")
        : "功率指令方式（0x0114 走 OEM 表，寄存器组合见校准结果报告）";
      const measText = pt.measured != null
        ? "实测: " + pt.measured + " dBm · 误差: " + (pt.err >= 0 ? "+" : "") + pt.err + " dB"
        : "功率计测量失败（无读数）";
      return "<b>" + pt.freq + " MHz @ " + pt.target + " dBm</b><br/>" + measText + "<br/>" + regText;
    };
    opt.xAxis.data = points.map(p => String(p.target));
    opt.xAxis.name = "目标功率 (dBm)";
    opt.yAxis.name = "误差 (dB)";
    opt.series = [{
      name: "误差", type: "bar", barWidth: "62%",
      data: points.map(p => ({
        value: p.err,
        itemStyle: { color: p.pass ? t.pass : t.fail, borderRadius: [3, 3, 0, 0] }
      }))
    }];
    opt.graphic = [
      { type: "line", shape: { x1: 52, y1: 0, x2: 52, y2: 0 }, silent: true }
    ];
    // 误差上下限参考线
    const limitMax = Math.max.apply(null, points.map(p => Math.abs(p.err)));
    opt.series.push({ name: "上限", type: "line", markLine: { symbol: "none", silent: true, lineStyle: { color: t.err, type: "dashed", width: 1 }, label: { show: false }, data: [{ yAxis: points[0] && points[0]._limits ? points[0]._limits.max : 0.5 }] } });
    opt.series.push({ name: "下限", type: "line", markLine: { symbol: "none", silent: true, lineStyle: { color: t.err, type: "dashed", width: 1 }, label: { show: false }, data: [{ yAxis: points[0] && points[0]._limits ? points[0]._limits.min : -0.5 }] } });
    void limitMax;
    ensure(el).setOption(opt, true);
  }

  /* ③ 收敛轨迹：目标功率 vs 实测功率（y=x 参考） */
  function renderConvergence(el, points) {
    const t = themeOf();
    const opt = baseOpt();
    opt.tooltip.formatter = function (p) {
      const pt = points[p.dataIndex];
      return pt.freq + " MHz @ " + pt.target + " dBm<br/>实测: " + pt.measured + " dBm · 误差: " + (pt.err >= 0 ? "+" : "") + pt.err + " dB";
    };
    opt.xAxis.name = "目标功率 (dBm)";
    opt.xAxis.type = "value";
    opt.xAxis.min = null;
    opt.yAxis.name = "实测功率 (dBm)";
    const minV = Math.min.apply(null, points.map(p => Math.min(p.target, p.measured))) - 1;
    const maxV = Math.max.apply(null, points.map(p => Math.max(p.target, p.measured))) + 1;
    opt.xAxis.min = minV; opt.xAxis.max = maxV;
    opt.yAxis.min = minV; opt.yAxis.max = maxV;
    opt.series = [
      {
        name: "y=x", type: "line", data: [[minV, minV], [maxV, maxV]],
        showSymbol: false, silent: true,
        lineStyle: { color: t.line, type: "dashed", width: 1 }
      },
      {
        name: "校准点", type: "scatter",
        data: points.map(p => ({
          value: [p.target, p.measured],
          itemStyle: { color: p.pass ? t.pass : t.fail, opacity: 0.85 },
          symbolSize: 9
        }))
      }
    ];
    ensure(el).setOption(opt, true);
  }

  function setTheme(theme) {
    currentTheme = theme;
    Object.keys(charts).forEach(id => {
      charts[id].dispose();
      delete charts[id];
    });
  }

  function resizeAll() {
    Object.keys(charts).forEach(id => charts[id].resize());
    // 兜底：遍历页面内所有 echarts 实例（功率遍历/功率扫描等自管图表不在注册表里，
    // 它们在隐藏选项卡中初始化时容器宽度为 0，切到页签后必须 resize 才能铺满容器）
    if (window.echarts) {
      document.querySelectorAll("[_echarts_instance_]").forEach(el => {
        try {
          const inst = echarts.getInstanceByDom(el);
          if (inst) inst.resize();
        } catch (e) { /* ignore */ }
      });
    }
  }

  window.Charts = {
    renderPowerTrend: renderPowerTrend,
    renderCalibBars: renderCalibBars,
    renderConvergence: renderConvergence,
    setTheme: setTheme,
    resizeAll: resizeAll
  };
})();
