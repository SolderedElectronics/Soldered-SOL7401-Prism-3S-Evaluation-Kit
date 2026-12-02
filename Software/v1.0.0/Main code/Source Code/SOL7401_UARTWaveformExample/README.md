# SOL7401_UARTWaveformExample

Single-board demo: upload a waveform from a PC to the SOL7401 EVK over the USB-C port (CP2102N USB-UART, USART1). Upload time is logged on the PC and on the board. Optionally the board then refreshes all segments with one color and reports the refresh timing.

Prebuilt binaries: `Main code/Code Build/SOL7401_UARTWaveformExample/` (`.hex`, `.elf`, `.map`, `.list`).

## Quick start

1. Flash `SOL7401_UARTWaveformExample.hex`.
2. Connect the USB-C cable. Close any serial terminal on that port: the script needs it.
3. Install pyserial and run the script:

```
pip install pyserial
python tools/upload_waveform.py COM5                      # Windows
python tools/upload_waveform.py /dev/tty.usbserial-XXXX   # macOS / Linux
python tools/upload_waveform.py COM5 --refresh 7          # upload, then refresh all segments blue
```

| Option | Default | Meaning |
|--------|---------|---------|
| `--file` | `tools/example_waveform.bin` | Waveform to send (max 30720 bytes) |
| `--baud` | 115200 | Must match `UART_BAUD` in `main.cpp` |
| `--chunk` | 256 | Bytes per data frame (1..1024) |
| `--refresh COLOR` | off | After the upload, refresh with color 0-9 and print the timing (~35 s) |
| `--trim` | off | Experimental, see below |
| `--verbose` | off | Print every answer from the board |

`tools/example_waveform.bin` is the default Soldered waveform: `S2200LUT` from `IST7400Library.cpp`, 30720 bytes, CRC32 `0xDA365217`. Only the first 522 bytes are non-zero.

## Example output (shape)

```
Board answered on COM5 at 115200 baud.
Waveform: 30720 bytes, CRC32 0xDA365217, 120 frames of up to 256 B

=== Upload result ===
  Board result                 OK
  CRC32 sent / received / flash 0xDA365217 / 0xDA365217 / 0xDA365217
  Host: START -> DONE            ....... ms
  Wire time at 115200 baud       ....... ms  (frame bytes x 10 bits / baud)
  Throughput (payload)           ..... B/s
  Board: START -> done           ....... ms
  Board: flash write calls       ....... ms  (RAM copy + 8 kB sector burns)
  Board: last call               ....... ms  (final burn + LUT rebuild)
  Frames resent / NAK / dup      0 / 0 / 0
```

Expected: the full 30 kB slot takes at least the wire time, about 2.8 s at 115200 baud. Each frame also waits for an ACK, which adds USB latency (roughly 1-2 ms per frame, depends on PC and OS). The real 522 bytes take about 50 ms on the wire. Measure on hardware.

## Protocol

Host to board, binary, one frame at a time (stop-and-wait):

```
0x55 0xAA | type (1) | len (2, LE) | payload (len) | CRC-16/CCITT-FALSE (2, LE) over type + len + payload
```

| Type | Payload | Board answer |
|------|---------|--------------|
| `P` ping | - | `PONG` |
| `S` start | size u32, CRC-32 u32 | `OK S` or `ERR S ...` |
| `D` data | seq u16, data | `ACK seq`; `NAK expected reason` on gap / bad CRC / overflow |
| `R` refresh | color u8 | `REFRESH key=value ...` (blocks ~35 s) |

After the last data frame the board sends `DONE key=value ...` with the result and timing. Board to host is text only; lines starting with `#` are log lines.

- Duplicates (host resent because an ACK was lost) are ACKed again but not written twice.
- The board polls the UART. That is safe because the host never sends while the board is busy (flash erase with interrupts off, printing, refresh).
- A new `S` drops any unfinished upload (`IST7400::resetWaveformChunked()`, added to this project's IST library copy).

## What happens on the board

1. `S`: reset the chunk state, remember size and CRC.
2. `D`: `ist.setWaveformChunkedDefault()` copies the chunk into an 8 kB RAM buffer. Each full buffer is burned into one flash sector of `S2200LUT` (0x08030000, 32 kB region, see linker script).
3. Last `D`: the rest is burned, the RAM LUT is rebuilt (`IST7400_Set_Temperature_WF_Zone(0)`), and the board compares CRC-32 of the received data and of the flash with the host CRC. The new waveform is active from the next refresh. No reboot needed, and it survives power cycles.
4. `R`: same steps as `IST7400::display(false)`, timed: fill colors, power on (LUT rebuilt from flash again), 200 ms settle, `IST7400_Display()` (waveform streamed to the IST chips frame by frame), power off.

The fixed 15.637 ms frame period and the SPI/frame counters are the same as in `SOL7401_CANWaveformExample`.

## Faster uploads

Set `UART_BAUD` in `main.cpp` (e.g. 921600 or 2000000, both divide cleanly from the 100 MHz USART1 clock), rebuild, and pass the same `--baud`. The log uses the same baud rate. The CP2102N's maximum rate and the PC driver limit what works; test before relying on it. Larger `--chunk` values reduce the per-frame ACK overhead.

## Limitations

- Once the first data frame is written, flash holds a mix of old and new waveform until the upload finishes. The board refuses `R` until a complete upload succeeds. If power is lost in that window, the board boots with a broken waveform: upload again before refreshing. There is no stored marker yet to detect this after a reset.
- `--trim` sends only the bytes up to the last non-zero one (522 instead of 30720). The rest of the slot is then not zero: the erased part of the first sector reads 0xFF, and the other sectors keep their old contents. That is fine only if SWTCON reads no further than the waveform header says. **Untested**: compare the display with a full upload before using it.
- Only one waveform slot. Uploading replaces the active waveform.
- The IST library's `burnIntoFlash()` returns without re-enabling interrupts on a flash error, so a flash error hangs the board.

## Building

STM32CubeIDE: **File → Import → Existing Projects into Workspace**, pick this folder, build. The `Debug/` makefiles contain absolute Windows paths from the original workspace and are regenerated by CubeIDE on import. The CAN library is still compiled, but this example does not use it.
