# SOL7401_CANWaveformExample

Two-board CAN-FD demo: the **master** sends its waveform LUT (`S2200LUT`, 30 kB) to the **slave**, and both boards log how long the transfer took over the debug UART.

Both boards run the **same firmware**. The role is picked at boot with the **MASTER/SLAVE switch** (`GPIO_MASTER_SLAVE`, PA4): HIGH = master, LOW = slave.

Prebuilt binaries: `Main code/Code Build/SOL7401_CANWaveformExample/` (`.hex`, `.elf`, `.map`, `.list`).

## Setup

1. Flash `SOL7401_CANWaveformExample.hex` to both boards.
2. Set the switch to MASTER on one board and to SLAVE on the other.
3. Connect the boards with the 5-pin JST-PH CAN cable. Close JP1/JP3 (120 Ω termination) on both boards.
4. Open a serial terminal on each board's USB-C port: 115200 baud, 8N1.
5. Power the slave first (or at the same time). The master pings the slave until it answers, then sends the waveform.
6. Press **BTN1** on the master to send the waveform again.

| Role | CAN ID | LED2 |
|------|--------|------|
| Master | `0x0100` | On while sending and waiting for the ACK |
| Slave | `0x0200` | On while receiving the waveform |

The IDs are set in RAM from the switch position. Nothing is written to the board-ID flash sector.

## Transfer modes

Set in `main.cpp`. Both boards must use the same setting.

| `WAVEFORM_TRANSFER_ACKED` | Method | Chunk | Pacing |
|---|---|---|---|
| `1` (default) | `CANProtocol::sendWaveformAcked()` | 53 B, 580 chunks | Slave ACKs every chunk; up to `WAVEFORM_WINDOW` (2) chunks in flight; lost frames/ACKs retransmitted |
| `0` | `CANProtocol::sendWaveform()` (original) | 56 B, 549 chunks | Fixed `HAL_Delay(5)` after every frame; only the last chunk is ACKed |

Acked frame payload (after the common 6-byte header): `[xferId][seqLo][seqHi][len][isLast][data...]`.
ACK/NACK payload: `[result][xferId][nextLo][nextHi]`, where `next` is the next chunk the slave expects (cumulative).

- In-order chunk: slave applies it, ACKs `next`.
- Duplicate (ACK was lost): slave does not apply it again, re-ACKs `next`.
- Gap (frame lost): slave NACKs with `next`; master goes back to that chunk (go-back-N).
- No progress for 200 ms (5 s while the last chunk is out): master resends the window; gives up after 10 timeouts in a row.
- Window of 2 keeps at most 2 data frames queued in the slave's 3-frame RX FIFO while its CPU stalls on a flash sector erase.

Other `CANProtocol` changes in this project's copy (`Drivers/CAN Library/CAN`, other examples untouched):
- `sendMessage()` sends the smallest CAN-FD length that fits (ACKs are 12-byte frames instead of 64), and copies into a padded buffer (the original passed short stack arrays to a 64-byte TX and read past them).
- `sendMessage()` busy-waits for TX complete instead of `HAL_Delay(1)` polls, which added 1-2 ms per frame.
- RX buffer is cleared before each receive, so short frames do not carry old bytes.
- `HAL_FDCAN_RxFifo0Callback()` in `main.cpp` no longer drains the FIFO from the ISR; `can.process()` polls it. The ISR path pushed into a `std::deque` (malloc) while the main loop popped it (free).

## What gets measured

**Master, acked mode** (DWT cycle counter, 10 ns resolution at 100 MHz SYSCLK):

| Line | Meaning |
|------|---------|
| `TOTAL (start -> last ACK)` | Until the slave has the waveform in flash and its LUT rebuilt |
| `Per chunk` | TOTAL / chunks |
| `Frames sent / retransmitted` | Retransmissions > 0 means frames or ACKs were lost |
| `ACK timeouts / NACKs` | How the losses were detected |
| `CRC32` | CRC-32 of the 30 kB that was sent |

Paced mode prints `TX time`, `Last frame -> slave ACK` and `TOTAL` as before.

**Slave**:

| Line | Meaning |
|------|---------|
| `Chunks / bytes` | Applied chunks vs expected (duplicates are not counted) |
| `First chunk -> LUT ready` | Slave-side transfer time |
| `Time in chunk callbacks` | Time spent in `setWaveformChunkedDefault()` (RAM copy + flash burns) |
| `Longest chunk callback` | Worst case, one 8 kB sector erase + program |
| `Last chunk (burn+LUT load)` | Final partial-sector burn + `IST7400_Set_Temperature_WF_Zone(0)` |
| `CRC32 received payload` | Must match the master's CRC |
| `CRC32 S2200LUT in flash` | Read back from flash; must match the received CRC |

The DWT counter is used instead of `HAL_GetTick()` because the IST library disables interrupts during flash erase/program, which stops SysTick.

Rough expectation (not measured yet): paced mode about 3 to 3.5 s. Acked mode is bounded by bus time (data frame ~0.45 ms + ACK ~0.2 ms at 250 kbit/s / 2 Mbit/s), slave processing and 4 sector erases, so a few hundred ms. Confirm on hardware by running both modes.

## Timed refresh after the transfer

After a successful transfer the master sends `DisplayTimed(color)` (new `CANProtocol` message `eDisplayTimed`). The slave sets all 64 segments to that color and runs the same steps as `IST7400::display(false)`, timing each one. It replies with a `DisplayTiming` struct, and both boards print it. The color starts at 7 (Blue) and advances on every BTN1 run. Slave LED1 is on during the refresh.

| Line | Meaning |
|------|---------|
| `Fill all segments (RAM)` | `setSegmentColor()` x64. RAM only, nothing sent to the IST |
| `Power on (rst+LUT+init+boost)` | `ist.powerOn()`: IST reset, LUT rebuilt from flash into RAM, register init, boost soft-start |
| `Settle (fixed delay)` | 200 ms `HAL_Delay` that `display()` does |
| `IST7400_Display (waveform)` | Waveform streamed to the IST chips frame by frame |
| `frames / per frame` | Frames output, time per frame (frame delay is 179 x 42 us = ~7.5 ms) |
| `SPI to IST` | Bytes bit-banged to the IST chips during the refresh, and time spent on it |
| `Power off` | Boost off sequence |
| `TOTAL refresh` | Sum of the above |

The SPI and frame counters are `g_istSpiBytes`, `g_istSpiCycles` and `g_istFrames`, added to this project's copy of `IST7400LibraryWrapper.h`.

### Fixed frame period

`IST7400_Display()` sends the waveform to the IST chips **during** the refresh, not before it. In each frame it looks up the LUT, sends 33 bytes over SPI to each chip, latches with LE, then calls the frame delay. Measured on 2026-11-26, -O0 build: 2230 frames, 15.637 ms each (6.78 ms SPI + 1.34 ms lookup + 7.52 ms fixed delay).

The panel colours depend on that whole period. With a fixed 7.52 ms delay, any change in code speed (optimization level, instrumentation, faster GPIO) would change the colours. In this project `IST7400_delay_one_frame_time_in_Display()` therefore waits only for the rest of `IST7400_FRAME_PERIOD_US` (15637 us, `IST7400Library.h`). It subtracts the lookup + SPI time it measured on the previous frame. The first frame of a refresh uses the old 7.52 ms delay.

- `frames / per frame` should read about 15637 us.
- `frame overruns` counts frames where lookup + SPI alone exceeded the period. It should stay 0.
- Changing `IST7400_FRAME_PERIOD_US` changes refresh time and colours. Validate on a panel first, and ideally get the intended frame rate of the S2200 waveform from E Ink.

## How the waveform is loaded and where it is stored

- `S2200LUT` (30 kB) lives in the **STM32H523 internal flash**. It is a `const` array in `IST7400Library.cpp`, placed in the `.userFlash` section, and its initial contents are the default Soldered waveform from the `.hex`.
- `ist.init()` and `ist.powerOn()` call `IST7400_Set_Temperature_WF_Zone(0)` from the precompiled SWTCON library. That parses the flash LUT and builds a working LUT in **MCU RAM** (heap, `malloc`).
- During `ist.display()` the MCU drives the IST7401D chips frame by frame over bit-banged SPI, using that RAM LUT and the `IST7400_delay_one_frame_time_in_Display()` frame timing.
- The waveform is **not stored on the IST7401D**. `IST7400_Display()` streams it on every refresh: per frame it reads the drive level of each output from the RAM LUT (`getWaveformData`), shifts it out with `SPI_DATA`, latches it with `LE`, and waits one frame time. `IST7400_Initial()` only writes voltage and timing registers.
- So the IST gets the waveform data on **every refresh**. That is inherent to the SWTCON design and costs nothing extra over CAN. The waveform only has to be sent over CAN, and burned into the MCU flash, **when it changes**.
- `powerOn()` also rebuilds the RAM LUT from flash on every power-up (`IST7400_Set_Temperature_WF_Zone(0)`). With `display(false)` that happens on every refresh and is part of `Power on` time.

Receive path on the slave:

1. `CANProtocol` gets a `Waveform` frame: `[len][isLast][up to 56 bytes]`.
2. `onWaveformChunk()` passes it to `IST7400::setWaveformChunkedDefault()`.
3. The library collects chunks in an 8 kB RAM buffer. When the buffer is full it erases one flash sector and programs it (`burnIntoFlash()`, interrupts disabled).
4. On the last chunk it burns the remainder, frees the buffer and calls `IST7400_Set_Temperature_WF_Zone(0)`. The new waveform is active right away and stays in flash after reset.
5. `CANProtocol` replies `Waveform / Success` to the master. This is the ACK the master times.

## Linker script change (required)

`STM32H523RETX_FLASH.ld` in this project defines a separate region for the waveform:

```ld
FLASH    (rx) : ORIGIN = 0x08000000, LENGTH = 192K
WAVEFORM (r)  : ORIGIN = 0x08030000, LENGTH = 32K   /* bank 1, sectors 24..27 */
...
.userFlash : { KEEP(*(.userFlash)) } >WAVEFORM
```

Without this, `.userFlash` is placed straight after `.rodata`, which is not sector-aligned. The library erases whole 8 kB sectors starting from the sector that contains `S2200LUT`, which would also erase code before it and the `.data` initialisers after it. The other examples (`SOL7401_CANExample`, `SOL7401_DisplayExample`) still have this problem if they receive a waveform.

## Known limitations

- If a transfer is aborted (master gives up, or paced mode loses a frame), the slave reports `transfer incomplete` after 2 s. Reset the slave before retrying: the IST library keeps its internal chunk state and has no public reset.
- Paced mode: flash erase stalls the slave CPU and the RX FIFO holds 3 frames (~15 ms at 5 ms pacing). If `Longest chunk callback` approaches that, frames are lost. Acked mode is not affected (window 2).
- Acked mode needs a unicast slave ID (not broadcast 0): every chunk expects exactly one ACK.
- `burnIntoFlash()` returns early on an erase or program error without re-enabling interrupts. A flash error leaves the slave hung.
- The master sends its own `S2200LUT`. To send a different waveform, replace the span passed to `can.sendWaveform()` in `masterSendWaveform()`.

## Building

STM32CubeIDE: **File → Import → Existing Projects into Workspace**, pick this folder, build. The `Debug/` makefiles contain absolute Windows paths from the original workspace and are regenerated by CubeIDE on import.
