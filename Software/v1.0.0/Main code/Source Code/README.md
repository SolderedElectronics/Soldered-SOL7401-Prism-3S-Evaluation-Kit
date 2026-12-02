# Source Code

All firmware source projects for the SOL7401 Prism 3S EVK. Each project is a self-contained STM32CubeIDE workspace.

## Projects

| Project | Purpose |
|---------|---------|
| `SOL7401_DisplayExample/` | Standalone display demo - initialises the IST7401D drivers and performs three display sequences |
| `SOL7401_CANExample/` | CAN-FD master/slave demo - master sends draw/display commands to slave boards over CAN |
| `SOL7401_CANWaveformExample/` | CAN-FD master/slave demo - master sends its 30 kB waveform LUT to a slave and logs transfer time over UART |
| `SOL7401_UARTWaveformExample/` | Single board - waveform upload from a PC over the USB-UART (CP2102N) with `tools/upload_waveform.py`, timed on both sides |
| `SOL7401_PeripheralExample/` | Peripheral demo - exercises the BQ27441 fuel gauge, M24C16 EEPROM, and microSD/FatFS |

See each project's own `README.md` for detailed build instructions, API reference, and expected behaviour.

## Tools

| Tool | Version |
|------|---------|
| IDE | STM32CubeIDE 1.16 or later |
| Toolchain | ARM GCC (bundled with CubeIDE) |
| HAL | STM32H5xx HAL (included in each project under `Drivers/`) |
| C++ standard | C++17 |
| MCU | STM32H523RET |

## Build notes

- Projects use **C++17**. Ensure the CubeIDE project settings have `-std=c++17` in compiler flags.
- `printf` output is routed to **USART1** (115200, 8N1) via a `_write` syscall override in `main.cpp`.
- The `Drivers/` folder inside each project contains a copy of the STM32H5xx HAL and all peripheral drivers. No external library installation is needed.
- The `IST7400Library.cpp` file contains the waveform LUT (`S2200LUT`) stored in a dedicated flash section (`.userFlash`). Modifying this section requires the linker script to have a `.userFlash` region defined.
- `SOL7401_DisplayExample/Drivers/` is the **reference (up-to-date) copy** of all shared drivers. Propagate changes to `SOL7401_CANExample/Drivers/` when updating drivers.
