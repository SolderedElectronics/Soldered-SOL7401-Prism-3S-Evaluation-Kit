#!/usr/bin/env python3
"""
Upload a waveform to the SOL7401 EVK over the USB-UART (CP2102N) and log how long it takes.

Board firmware: SOL7401_UARTWaveformExample.

Usage:
    pip install pyserial
    python upload_waveform.py /dev/tty.usbserial-XXXX            # macOS / Linux
    python upload_waveform.py COM5                                # Windows
    python upload_waveform.py COM5 --refresh 7                    # upload, then refresh in blue
    python upload_waveform.py COM5 --baud 921600                  # firmware UART_BAUD must match

Protocol (host -> board, binary):
    0x55 0xAA | type (1) | len (2, LE) | payload (len) | CRC-16/CCITT-FALSE (2, LE) over type+len+payload
    'P' ping            -> "PONG"
    'S' start           payload: size u32, crc32 u32        -> "OK S" | "ERR S ..."
    'D' data            payload: seq u16, chunk             -> "ACK seq" | "NAK expected reason"
    'R' refresh         payload: color u8                   -> "REFRESH key=value ..."
After the last data frame the board also sends "DONE key=value ...".
Board -> host is text only. Lines starting with '#' are log lines.
One frame is sent at a time; the next one only after the answer (stop-and-wait).
"""

import argparse
import os
import struct
import sys
import time
import zlib

try:
    import serial
except ImportError:
    sys.exit("pyserial is missing: pip install pyserial")

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
DEFAULT_FILE = os.path.join(SCRIPT_DIR, "example_waveform.bin")
SLOT_BYTES = 30 * 1024

COLORS = ["White", "Pink", "Red", "Orange", "Yellow", "Green", "Turquoise", "Blue", "Purple", "Black"]


def crc16_ccitt_false(data: bytes) -> int:
    crc = 0xFFFF
    for byte in data:
        crc ^= byte << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc


def make_frame(ftype: str, payload: bytes = b"") -> bytes:
    body = ftype.encode("ascii") + struct.pack("<H", len(payload)) + payload
    return b"\x55\xAA" + body + struct.pack("<H", crc16_ccitt_false(body))


def parse_kv(line: str) -> dict:
    out = {}
    for item in line.split()[1:]:
        if "=" in item:
            k, v = item.split("=", 1)
            out[k] = v
    return out


def fmt_ms(us) -> str:
    return f"{int(us) / 1000:10.3f} ms"


class Board:
    def __init__(self, port: str, baud: int, verbose: bool):
        # Keep DTR/RTS low so opening the port does not disturb the board.
        self.ser = serial.Serial()
        self.ser.port = port
        self.ser.baudrate = baud
        self.ser.timeout = 0.05
        self.ser.dtr = False
        self.ser.rts = False
        self.ser.open()
        self.verbose = verbose
        self.buf = b""

    def close(self):
        self.ser.close()

    def send(self, frame: bytes):
        self.ser.write(frame)
        self.ser.flush()

    def read_line(self, timeout_s: float):
        """Next non-log line, or None on timeout. Log lines ('#') are printed."""
        deadline = time.perf_counter() + timeout_s
        while True:
            nl = self.buf.find(b"\n")
            if nl >= 0:
                raw, self.buf = self.buf[:nl], self.buf[nl + 1:]
                line = raw.decode("ascii", errors="replace").strip()
                if not line:
                    continue
                if line.startswith("#"):
                    print(f"  [board] {line[1:].strip()}")
                    continue
                if self.verbose:
                    print(f"  <- {line}")
                return line
            if time.perf_counter() >= deadline:
                return None
            self.buf += self.ser.read(self.ser.in_waiting or 1)

    def request(self, frame: bytes, expect: str, timeout_s: float, retries: int = 3):
        """Send a frame and wait for a line starting with `expect`."""
        for _ in range(retries):
            self.send(frame)
            deadline = time.perf_counter() + timeout_s
            while True:
                line = self.read_line(max(0.0, deadline - time.perf_counter()))
                if line is None:
                    break
                if line.startswith(expect):
                    return line
                if line.startswith("ERR"):
                    raise RuntimeError(line)
        raise TimeoutError(f"no '{expect}' answer")


def upload(board: Board, data: bytes, chunk: int, baud: int):
    crc = zlib.crc32(data) & 0xFFFFFFFF
    chunks = [data[i:i + chunk] for i in range(0, len(data), chunk)]
    wire_bytes = sum(len(make_frame("D", b"\0\0" + c)) for c in chunks)

    print(f"Waveform: {len(data)} bytes, CRC32 0x{crc:08X}, {len(chunks)} frames of up to {chunk} B")

    t0 = time.perf_counter()
    board.request(make_frame("S", struct.pack("<II", len(data), crc)), "OK S", 1.0)
    t_start_ok = time.perf_counter()

    resent = 0
    nak = 0
    seq = 0
    done_line = None

    while seq < len(chunks):
        last = seq == len(chunks) - 1
        frame = make_frame("D", struct.pack("<H", seq) + chunks[seq])
        board.send(frame)

        # The last chunk includes the final flash burn and the LUT rebuild.
        deadline = time.perf_counter() + (10.0 if last else 2.0)
        advanced = False
        while not advanced:
            line = board.read_line(max(0.0, deadline - time.perf_counter()))
            if line is None:
                resent += 1
                if resent > 20:
                    raise TimeoutError(f"no answer for frame {seq}")
                break  # resend the same frame
            if line.startswith("ACK "):
                if int(line.split()[1]) == seq:
                    seq += 1
                    advanced = True
            elif line.startswith("NAK "):
                nak += 1
                seq = int(line.split()[1])
                advanced = True
            elif line.startswith("ERR"):
                raise RuntimeError(line)

    # DONE follows the last ACK.
    while done_line is None:
        line = board.read_line(10.0)
        if line is None:
            raise TimeoutError("no DONE line")
        if line.startswith("DONE"):
            done_line = line
    t_end = time.perf_counter()

    d = parse_kv(done_line)
    total_s = t_end - t0
    wire_s = wire_bytes * 10 / baud

    print()
    print("=== Upload result ===")
    print(f"  Board result                 {'OK' if d.get('ok') == '1' else 'FAILED'}")
    print(f"  CRC32 sent / received / flash 0x{crc:08X} / 0x{d.get('crc')} / 0x{d.get('flash_crc')}")
    print(f"  Host: START -> DONE          {fmt_ms(total_s * 1e6)}")
    print(f"  Host: data phase             {fmt_ms((t_end - t_start_ok) * 1e6)}")
    print(f"  Wire time at {baud} baud     {fmt_ms(wire_s * 1e6)}  (frame bytes x 10 bits / baud)")
    print(f"  Throughput (payload)         {len(data) / total_s:10.0f} B/s")
    print(f"  Board: START -> done         {fmt_ms(d.get('total_us', 0))}")
    print(f"  Board: first data -> done    {fmt_ms(d.get('rx_us', 0))}")
    print(f"  Board: flash write calls     {fmt_ms(d.get('cb_us', 0))}  (RAM copy + 8 kB sector burns)")
    print(f"  Board: longest call          {fmt_ms(d.get('cb_max_us', 0))}")
    print(f"  Board: last call             {fmt_ms(d.get('last_us', 0))}  (final burn + LUT rebuild)")
    print(f"  Frames resent / NAK / dup    {resent} / {nak} / {d.get('dup')}")
    print(f"  Bad frames / UART errors     {d.get('bad')} / {d.get('uart_err')}")
    return d.get("ok") == "1"


def refresh(board: Board, color: int):
    name = COLORS[color] if 0 <= color < len(COLORS) else "?"
    print()
    print(f"=== Refresh, all segments color {color} ({name}) - takes ~35 s ===")
    t0 = time.perf_counter()
    line = board.request(make_frame("R", bytes([color])), "REFRESH", 90.0, retries=1)
    host_us = (time.perf_counter() - t0) * 1e6
    r = parse_kv(line)
    print(f"  Board result                 {'OK' if r.get('ok') == '1' else 'FAILED (IST busy timeout)'}")
    print(f"  Fill all segments (RAM)      {fmt_ms(r.get('fill_us', 0))}")
    print(f"  Power on                     {fmt_ms(r.get('power_on_us', 0))}  (reset, LUT from flash, init, boost)")
    print(f"  Settle                       {fmt_ms(r.get('settle_us', 0))}")
    print(f"  IST7400_Display              {fmt_ms(r.get('display_us', 0))}")
    print(f"    frames / per frame         {r.get('frames')} / {r.get('per_frame_us')} us (target {r.get('target_us')} us)")
    print(f"    frame overruns             {r.get('overruns')}")
    print(f"    SPI to IST                 {r.get('spi_bytes')} bytes in {int(r.get('spi_us', 0)) / 1000:.3f} ms")
    print(f"  Power off                    {fmt_ms(r.get('power_off_us', 0))}")
    print(f"  TOTAL refresh (board)        {fmt_ms(r.get('total_us', 0))}")
    print(f"  Host request -> answer       {fmt_ms(host_us)}")


def main():
    ap = argparse.ArgumentParser(description="Upload a waveform to the SOL7401 EVK over USB-UART and time it.")
    ap.add_argument("port", help="serial port, e.g. COM5 or /dev/tty.usbserial-XXXX")
    ap.add_argument("--file", default=DEFAULT_FILE, help="waveform file (default: example_waveform.bin)")
    ap.add_argument("--baud", type=int, default=115200, help="must match UART_BAUD in the firmware")
    ap.add_argument("--chunk", type=int, default=256, help="bytes per data frame, 1..1024 (default 256)")
    ap.add_argument("--trim", action="store_true",
                    help="EXPERIMENTAL: strip trailing zero bytes before sending (see README)")
    ap.add_argument("--refresh", type=int, metavar="COLOR",
                    help="after the upload, refresh all segments with this color (0-9) and log the timing")
    ap.add_argument("--verbose", action="store_true", help="print every answer line")
    args = ap.parse_args()

    if not 1 <= args.chunk <= 1024:
        sys.exit("--chunk must be 1..1024")

    with open(args.file, "rb") as f:
        data = f.read()

    if args.trim:
        trimmed = data.rstrip(b"\x00")
        print(f"--trim: sending {len(trimmed)} of {len(data)} bytes. Untested: the rest of the slot is NOT "
              f"cleared to zero on the board. Check the display before relying on it.")
        data = trimmed

    if not data or len(data) > SLOT_BYTES:
        sys.exit(f"waveform must be 1..{SLOT_BYTES} bytes, file has {len(data)}")

    board = Board(args.port, args.baud, args.verbose)
    try:
        time.sleep(0.1)
        board.ser.reset_input_buffer()
        board.request(make_frame("P"), "PONG", 0.5, retries=6)
        print(f"Board answered on {args.port} at {args.baud} baud.")

        ok = upload(board, data, args.chunk, args.baud)

        if args.refresh is not None:
            if ok:
                refresh(board, args.refresh)
            else:
                print("Refresh skipped, upload failed.")
        sys.exit(0 if ok else 1)
    except (TimeoutError, RuntimeError) as e:
        sys.exit(f"Error: {e}")
    finally:
        board.close()


if __name__ == "__main__":
    main()
