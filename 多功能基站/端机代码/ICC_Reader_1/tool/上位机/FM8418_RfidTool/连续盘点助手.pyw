"""FM8418 单天线连续盘点配置。仅通过 RAM 设置，盘点由 UHFTool 启停。"""
from functools import reduce
from operator import xor
from struct import pack, unpack
from time import monotonic, sleep
import tkinter as tk
from tkinter import ttk

import serial
from serial.tools import list_ports

# 与 host_cmd_prot1.c 的 FreqCfg_List 一致，单位 kHz。
GROUPS = (("FCC", 48, 902750, 500, 50), ("ETSI", 120, 865700, 600, 4),
          ("China840", 96, 840125, 250, 20), ("China920", 96, 920125, 250, 20))
OLD = "未识别到连续盘点版本。请在 muti_Reader 的 mac.uvprojx 中 Rebuild 后 Download。"


def frequencies(region):
    _, _, start, step, count = GROUPS[region]
    return range(start, start + step * count, step)


def describe(flags):
    if not flags:
        return "尚无盘点记录。"
    if flags == 16:
        return "上次盘点在完成配置检查前失败。"
    missing = [name for bit, name in ((1, "无限轮"), (2, "定频"), (4, "单天线")) if not flags & bit]
    result = "已进入连续开场模式" if flags & 8 else "使用普通调度" if flags & 32 else "未确认连续开场"
    if missing:
        result += "，未满足" + "、".join(missing)
    return "上次盘点" + result + ("，发生故障。" if flags & 16 else "。")


class DeviceError(RuntimeError):
    pass


class Reader:
    def __init__(self, port):
        self.port = port
        self.seq = 0

    def request(self, ins, p, data, expected=0):
        self.seq = (self.seq + 1) & 255
        body = pack("<BBH4B", self.seq, 0, 4 + len(data), 5, ins, 0, p) + data
        packet = b"\x02" + body + bytes([reduce(xor, body), 3])
        if self.port.write(packet) != len(packet):
            raise IOError("串口指令发送不完整。")
        deadline = monotonic() + 1.5
        buf = bytearray()
        while monotonic() < deadline:
            part = self.port.read(1)
            if not part or (not buf and part != b"\x02"):
                continue
            buf.extend(part)
            if len(buf) < 5:
                continue
            size = int.from_bytes(buf[3:5], "little") + 7
            if not 11 <= size <= 800:
                raise IOError("应答长度异常，请检查波特率。")
            if len(buf) < size:
                continue
            if buf[-1] != 3 or reduce(xor, buf[1:-1]):
                raise IOError("应答帧尾或 BCC 校验失败。")
            # 心跳会沿用上一条命令的帧头，必须按载荷识别。
            if (buf[1:3] != body[:2] or buf[5:8] != bytes([0x85, ins, 0])
                    or buf[8:-2] == b"\x00\x40"):
                buf.clear()
                continue
            if buf[8]:
                raise DeviceError(f"指令 0x{ins:02X} 返回错误 0x{buf[8:-2].hex().upper()}。")
            if len(buf) != expected + 11:
                raise IOError("应答数据长度不符。")
            return bytes(buf[9:-2])
        raise TimeoutError(f"指令 0x{ins:02X} 应答超时，请检查串口和波特率。")

    def read(self, addr):
        return unpack("<I", self.request(0x51, 1, pack("<I", addr), 4))[0]

    def version(self):
        return ".".join(map(str, self.read(0x0000).to_bytes(4, "big")))

    def parameter(self, tag, length):
        # 读运行中的 RAM 配置，原工具连接时显示的可能是 Flash 里的旧值。
        result = self.request(0x58, 0, bytes([0, tag]), length + 2)
        if result[:2] != bytes([tag, length]):
            raise IOError("天线配置应答不匹配。")
        return result[2:]

    def status(self):
        try:
            value = self.read(0x0119)
        except DeviceError as exc:
            raise RuntimeError(OLD) from exc
        if value >> 16 != 0x4349:
            raise RuntimeError(OLD)
        return value & 0xFFFF

    def configure(self, region, khz):
        if not 0 <= region < len(GROUPS) or khz not in frequencies(region):
            raise ValueError("请选择分频组及频点。")
        self.status()
        if self.read(0xF000) or self.read(0x0110) & 1:
            raise RuntimeError("请先停止盘点并关闭手动连续发射。")
        mask = int.from_bytes(self.parameter(0x31, 2), "little")
        if not mask or mask & (mask - 1):
            raise RuntimeError("请用原上位机只启用一根天线，点击“写入配置”后重试。")
        ant = mask.bit_length() - 1
        if not any(unpack("<16I", self.parameter(tag, 64))[ant] for tag in (0x33, 0x34)):
            raise RuntimeError(f"ANT{ant} 的盘点时间和次数不能同时为 0。")
        self.request(0x5B, 0, pack("<BBI", region, 0, khz))
        # 0x5B 先应答，端机随后异步计算 PLL。等命令执行完再核对结果。
        deadline = monotonic() + 2
        while self.read(0xF000):
            if monotonic() >= deadline:
                raise TimeoutError("定频执行超时，未写入轮次。")
            sleep(0.02)
        div = GROUPS[region][1]
        pll = (div << 16) | (khz * div * 4 // 48000)
        if self.read(0x010D) != pll or self.read(0x010E) != 0x14070000:
            raise RuntimeError("定频回读不符，未写入轮次。")
        # 原工具连接时可能重新写入协议号，触发端机从 RAM 恢复轮次。
        # 同帧指定不掉电保存，使本次及连接时的协议号刷新均不改 Flash。
        self.request(0x57, 0, bytes.fromhex("01 01 00 38 04 FF FF 00 00"))
        if (self.read(0x0700) != 0xFFFF or self.parameter(0x38, 4) != pack("<I", 0xFFFF)
                or self.parameter(0x01, 1) != b"\x00"):
            raise RuntimeError("无限轮或临时保存模式回读不符。")
        return ant


def main():
    root = tk.Tk()
    root.title("FM8418 连续盘点助手")
    panel = ttk.Frame(root, padding=16)
    panel.pack(fill="both", expand=True)
    ttk.Label(panel, text="请先在原上位机停止盘点、断开串口。助手不会启动发射。").grid(
        columnspan=2, sticky="w", pady=(0, 10))

    def combo(row, col, name, values=()):
        box = ttk.LabelFrame(panel, text=name, padding=6)
        box.grid(row=row, column=col, sticky="ew", padx=3, pady=4)
        field = ttk.Combobox(box, state="readonly", values=values, width=23)
        field.pack(fill="x")
        return field

    port = combo(1, 0, "串口")
    port.configure(postcommand=lambda: port.configure(values=[p.device for p in list_ports.comports()]))
    baud = combo(1, 1, "波特率", (2400, 4800, 9600, 19200, 38400, 57600, 115200, 230400, 460800, 921600))
    baud.set("115200")
    group = combo(2, 0, "分频组", [f"{name}  /  {div}" for name, div, *_ in GROUPS])
    freq = combo(2, 1, "频点 (MHz)")

    def change_group(_):
        freq.set("")
        freq.configure(values=[f"{v / 1000:.3f}" for v in frequencies(group.current())])

    group.bind("<<ComboboxSelected>>", change_group)
    text = tk.StringVar(value="仅供屏蔽或传导测试。临时设置定频、无限轮和关闭掉电保存，保留天线和功率。")

    def run(write):
        if not port.get() or (write and freq.current() < 0):
            text.set("请选择串口。配置前还需要选择分频组和频点。")
            return
        text.set("正在核对端机，请稍候…")
        root.update_idletasks()
        version = ""
        try:
            with serial.Serial(port.get(), int(baud.get()), timeout=0.05, write_timeout=1) as link:
                reader = Reader(link)
                version = f"MAC {reader.version()}  ·  "
                if write:
                    region = group.current()
                    ant = reader.configure(region, frequencies(region)[freq.current()])
                    result = (f"已核对 ANT{ant}、{freq.get()} MHz、无限轮。串口已释放。\n"
                              "请用原上位机连接后直接点“启动”，不要再次写入配置。")
                else:
                    result = describe(reader.status())
            text.set(version + result)
        except (OSError, ValueError, RuntimeError) as exc:
            text.set(version + f"操作未完成。{exc}" + (" 请勿启动盘点，核对后重试。" if write else ""))

    for col, label in enumerate(("只读检查版本和上次盘点", "配置并回读")):
        ttk.Button(panel, text=label, command=lambda c=col: run(c)).grid(
            row=3, column=col, sticky="ew", padx=3, pady=10)
    ttk.Label(panel, textvariable=text, wraplength=420, justify="left").grid(
        row=4, columnspan=2, sticky="w")
    root.mainloop()


if __name__ == "__main__":
    main()
