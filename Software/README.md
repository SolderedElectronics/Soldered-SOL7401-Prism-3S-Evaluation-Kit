# Software

This folder contains all firmware and software for the SOL7401 Prism™ 3S Evaluation Board (EVK), organised by version.

> **Versioning policy:** Each release is isolated in its own subfolder (e.g., `v1.0.0/`). Once a version is released, **only a new version folder may be created for changes** - existing release folders must not be modified.

## Current release: v1.0.0

```
v1.0.0/
├── Libraries/
│   ├── BQ27441/                 BQ27441DRZR-G1A fuel gauge driver (I2C)
│   ├── CANProtocol/             CAN-FD master/slave protocol + span.h polyfill
│   ├── EEPROM/                  M24C16-RMN6TP EEPROM driver (I2C)
│   └── IST7400Library/          IST7401D TCON wrapper + pre-compiled SWTCON .a files
├── Test Code/
│   ├── README.md                Build + upload instructions for test firmware
│   └── SOL7401_TestFirmware/    Manufacturing QA firmware (STM32CubeIDE project)
└── Main code/
    ├── Code Build/              Release binaries (.hex / .elf) and flash instructions
    └── Source Code/
        ├── SOL7401_DisplayExample/     Standalone display demo
        ├── SOL7401_CANExample/         CAN-FD master/slave demo
        └── SOL7401_PeripheralExample/  BQ27441 / EEPROM / microSD demo
```

## Development environment

| Requirement | Details |
|-------------|---------|
| IDE | STM32CubeIDE 1.16 or later |
| Toolchain | ARM GCC (bundled with CubeIDE) |
| HAL | STM32H5xx HAL (included in each project under `Drivers/`) |
| C++ standard | C++17 |
| Target MCU | STM32H523RET |

## How to build

1. Launch STM32CubeIDE.
2. **File → Import → Existing Projects into Workspace**.
3. Browse to the project folder (e.g., `Main code/Source Code/SOL7401_DisplayExample`).
4. Select the project and click **Finish**.
5. Right-click the project → **Build Project** (or `Ctrl+B`).
6. Output `.elf` and `.hex` appear in the `Debug/` or `Release/` subfolder.

## How to flash

Use an ST-Link V2/V3 via the PROGRAMMING/DEBUG header (SWCLK=PA14, SWDIO=PA13):

- **STM32CubeIDE:** Run → Debug or Run → Run.
- **STM32CubeProgrammer (CLI):** `STM32_Programmer_CLI -c port=SWD -w firmware.hex -v -rst`
- **USB-C bootloader:** Hold BOOT0, press RESET, then use STM32CubeProgrammer with UART at 115200 baud.

## Debug UART

All firmware routes `printf` to **USART1** at **115200 baud, 8N1** via the `_write` syscall. The USART1 pins (PA9 TX / PA10 RX) are accessible through the CP2102N USB-UART converter on the USB-C port, or directly via the debug header.

## Shared driver components

All main code projects share the same peripheral drivers under each project's `Drivers/` folder:

| Driver | Purpose | Interface |
|--------|---------|-----------|
| `IST Library/IST7400Library` | E Ink Prism 3S TCON wrapper | Bit-banged SPI (GPIO) |
| `CAN Library/CAN` | CAN-FD master/slave protocol | FDCAN2 |
| `BQ27411 Library/BQ27441` | Fuel gauge / battery monitor | I2C1 (PB6/PB7) |
| `EEPROM Library/EEPROM` | M24C16 non-volatile storage | I2C3 (PA8/PC9) |
| `STM32H5xx_HAL_Driver` | STM32 hardware abstraction layer | - |
| `CMSIS` | ARM Cortex-M33 core support | - |


## Peripheral usage examples

The [`SOL7401_PeripheralExample`](v1.0.0/Main%20code/Source%20Code/SOL7401_PeripheralExample/README.md) project is the best starting point for using individual onboard peripherals outside of the display/CAN examples - it runs a self-contained example for each and prints pass/fail results over USART1:

| Peripheral | Location |
|------------|----------|
| BQ27441 fuel gauge (I2C1) | `v1.0.0/Main code/Source Code/SOL7401_PeripheralExample/Core/Src/bq27441Example.cpp` |
| M24C16 EEPROM (I2C3) | `v1.0.0/Main code/Source Code/SOL7401_PeripheralExample/Core/Src/EEPROMExample.cpp` |
| MicroSD / FatFS (SPI2) | `v1.0.0/Main code/Source Code/SOL7401_PeripheralExample/Core/Src/SDCardExample.cpp` |

The `SOL7401_TestFirmware` project exercises the same peripherals as part of the manufacturing QA sequence - see [Test Code/README.md](v1.0.0/Test%20Code/README.md).
