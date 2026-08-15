const L = globalThis.EPCB_LayerId || eda.EPCB_LayerId || {};
const S = globalThis.EPCB_PrimitivePadShapeType || eda.EPCB_PrimitivePadShapeType || {};
const T = globalThis.EPCB_PrimitivePadType || eda.EPCB_PrimitivePadType || {};
const DOC = globalThis.EDMT_EditorDocumentType || eda.EDMT_EditorDocumentType || {};
const TOP = L.TOP ?? 1;
const TOP_SILK = L.TOP_SILKSCREEN ?? 3;
const TOP_ASM = L.TOP_ASSEMBLY ?? 9;
const RECT = S.RECTANGLE ?? "RECT";
const NORMAL = T.NORMAL ?? 0;
const MM = 39.37007874015748;
const mm = (v) => Number((v * MM).toFixed(4));
const name = "UTQFN-2X2-12AL_EP0.92_P0.50";
const project = await eda.dmt_Project.getCurrentProjectInfo();
if (!project) return "Error: 请先打开一个 EasyEDA 项目和 PCB/封装文档。";
const doc = await eda.dmt_SelectControl.getCurrentDocumentInfo();
if (DOC.PCB && doc?.documentType !== DOC.PCB) return "Error: 当前活动文档不是 PCB/封装编辑器，请切换到 PCB 或封装文档后再执行。";
async function pad(num, x, y, w, h, rot = 0) {
  return await eda.pcb_PrimitivePad.create(TOP, String(num), mm(x), mm(y), rot, [RECT, mm(w), mm(h), 0], "", null, 0, 0, 0, false, NORMAL, undefined, null, null, false);
}
async function line(layer, x1, y1, x2, y2, width = 0.03) {
  return await eda.pcb_PrimitiveLine.create("", layer, mm(x1), mm(y1), mm(x2), mm(y2), mm(width), false);
}
const pads = [
  [1, -1.20, 0.50, 0.50, 0.20, 0],
  [2, -1.20, 0.00, 0.50, 0.20, 0],
  [3, -1.20, -0.50, 0.50, 0.20, 0],
  [4, -0.50, -1.20, 0.50, 0.20, 90],
  [5, 0.00, -1.20, 0.50, 0.20, 90],
  [6, 0.50, -1.20, 0.50, 0.20, 90],
  [7, 1.20, -0.50, 0.50, 0.20, 0],
  [8, 1.20, 0.00, 0.50, 0.20, 0],
  [9, 1.20, 0.50, 0.50, 0.20, 0],
  [10, 0.50, 1.20, 0.50, 0.20, 90],
  [11, 0.00, 1.20, 0.50, 0.20, 90],
  [12, -0.50, 1.20, 0.50, 0.20, 90],
  [13, 0.00, 0.00, 0.92, 0.92, 0]
];
for (const p of pads) await pad(...p);
await line(TOP_ASM, -1.00, -1.00, 1.00, -1.00, 0.025);
await line(TOP_ASM, 1.00, -1.00, 1.00, 1.00, 0.025);
await line(TOP_ASM, 1.00, 1.00, -1.00, 1.00, 0.025);
await line(TOP_ASM, -1.00, 1.00, -1.00, -1.00, 0.025);
await line(TOP_SILK, -1.32, 1.32, -0.78, 1.32, 0.10);
await line(TOP_SILK, -1.32, 1.32, -1.32, 0.78, 0.10);
await line(TOP_SILK, 1.32, 1.32, 0.78, 1.32, 0.10);
await line(TOP_SILK, 1.32, 1.32, 1.32, 0.78, 0.10);
await line(TOP_SILK, 1.32, -1.32, 0.78, -1.32, 0.10);
await line(TOP_SILK, 1.32, -1.32, 1.32, -0.78, 0.10);
await line(TOP_SILK, -1.32, -1.32, -0.78, -1.32, 0.10);
await line(TOP_SILK, -1.32, -1.32, -1.32, -0.78, 0.10);
await eda.pcb_PrimitivePad.create(TOP_SILK, "PIN1_MARK", mm(-1.43), mm(1.43), 0, [S.ELLIPSE ?? "ELLIPSE", mm(0.20), mm(0.20)], "", null, 0, 0, 0, false, T.MARK_POINT ?? 2, undefined, null, null, false);
if (eda.pcb_PrimitiveString?.create) {
  await eda.pcb_PrimitiveString.create(TOP_SILK, mm(-1.65), mm(-1.72), name, "Arial", mm(0.25), mm(0.03), undefined, 0, false, 0, false, false);
}
return { name, createdPads: pads.length, unit: "PCB API coordinate = 1 mil; all source dimensions are converted from mm" };
