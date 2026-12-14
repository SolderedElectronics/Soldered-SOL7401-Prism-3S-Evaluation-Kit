# SOL7401 Prism™ 3S Evaluation Board (EVK)

![SOL7401 Prism™ 3S Evaluation Board (EVK)](Documents/SOL7401.png)

## Project overview
The SOL7401 is an evaluation kit (EVK) for the E Ink Prism 3S multi-color electrophoretic display. The kit provides a convenient platform for developing products with E Ink Prism 3S technology. It includes firmware examples for driving an 8-inch segmented panel directly and over a CAN-FD bus network. Built around the STM32H523RET microcontroller and four IST7401D timing controller ICs.

## Hardware overview

| Component | Description |
|-----------|-------------|
| MCU | STM32H523RET (ARM Cortex-M33) |
| Panel | 8-inch E Ink Prism 3S - 64 segments, 62 independently addressable |
| Display drivers | IST7401D ×4 (cascaded, bit-banged SPI) - IST1–IST3: 16 segments each; IST4: 14 segments |
| CAN bus | FDCAN2, CAN-FD, 250 kbit/s nominal - 5-pin JST-PH connector (CAN + power + GPIO_SYNC) |
| USB | USB-C → CP2102N → USART1 (PA9 TX / PA10 RX) - programming and debug |
| SWD | PROGRAMMING/DEBUG header - SWCLK=PA14, SWDIO=PA13 |
| Battery charger | BQ25306RTER - max 4.18 V, 1.8 A fast charge |
| Battery fuel gauge | BQ27441DRZR-G1A - SoC, remaining capacity, I2C1 (PB6/PB7) |
| EEPROM | M24C16-RMN6TP - 2 kB non-volatile, I2C3 (PA8/PC9) |
| MicroSD | SPI2 via FatFS |
| Debug UART | USART1 @ 115200 baud, 8N1 (printf output) |
| Debug I/O | 2× LED (PC0, PC3), 2× button (PB4, PB5), RESET button, BOOT0 button |
| Switches | PWR LED (power indicator), MASTER/SLAVE (PA4) |
| Jumpers | JP1/JP3: CAN termination resistors; JP4/JP5: CAN loopback mode |

## Power supply options

The board can be powered through any of the following:

1. **USB-C port** (5 V input, charges battery via BQ25306RTER)
2. **CAN 5-pin JST-PH connector** (from another SOL7401 board)
3. **Li-Ion battery** (3.6 V, connected to the onboard JST battery connector)

## Quick start

1. Install [STM32CubeIDE](https://www.st.com/en/development-tools/stm32cubeide.html).
2. Import the desired project:
   - **Display example** - `Software/v1.0.0/Main code/Source Code/SOL7401_DisplayExample`
     Demonstrates standalone display control: draws pixels by (x, y) coordinate and triggers panel refresh.
   - **CAN example** - `Software/v1.0.0/Main code/Source Code/SOL7401_CANExample`
     CAN-FD master/slave: master sends draw and display commands to one or more slave boards.
   - **Peripheral example** - `Software/v1.0.0/Main code/Source Code/SOL7401_PeripheralExample`
     Exercises the BQ27441 fuel gauge, M24C16 EEPROM, and microSD card independently of the display.
3. Build the project (`Ctrl+B`).
4. Flash via ST-Link (SWD) or USB-C (UART bootloader with BOOT0).
5. Open a serial terminal on **USART1 at 115200 baud, 8N1** to monitor debug output.

## Display color indices (Soldered waveform)

| Index | Color     | Index | Color     |
|-------|-----------|-------|-----------|
| 0     | White     | 5     | Green     |
| 1     | Pink      | 6     | Turquoise |
| 2     | Red       | 7     | Blue      |
| 3     | Orange    | 8     | Purple    |
| 4     | Yellow    | 9     | Black     |

## Master / Slave mode

The MASTER/SLAVE switch (PA4) selects the operating mode at boot:

| Switch | Role | CAN ID |
|--------|------|--------|
| HIGH | Master - sends commands to slave boards | `0x0100` (fixed) |
| LOW | Slave - executes commands from master, drives local panel | Assigned via firmware |

## Repository folder structure

```
Soldered-SOL7401-Prism-3S-Evaluation-Kit/
├── README.md
├── LICENSE
├── Product Version Confirmation.xlsx
├── Documents/
│   ├── SOL7401.png
│   └── Soldered_SOL7401_Datasheet.pdf
├── Hardware/
│   ├── README.md
│   └── v2.0.0/
│       ├── CAD/                     (Altium Designer project)
│       ├── OUTPUTS/                 (schematics PDF, Gerbers, BOM, STEP, drawings)
│       └── PCBA/                    (BOM, pick-and-place, assembly drawings)
├── Mechanical/
│   ├── README.md
│   └── Enclosure STL Files/         (board holder, panel holder top/bottom)
└── Software/
    ├── README.md
    └── v1.0.0/
        ├── Libraries/               (BQ27441, CANProtocol, EEPROM, IST7400Library)
        ├── Test Code/
        │   ├── README.md
        │   ├── SOL7401 EVK Board Testing and Programming tutorial.docx
        │   └── SOL7401_TestFirmware/
        └── Main code/
            ├── Code Build/          (release binaries)
            └── Source Code/
                ├── SOL7401_DisplayExample/
                ├── SOL7401_CANExample/
                ├── SOL7401_CANWaveformExample/
                ├── SOL7401_UARTWaveformExample/
                └── SOL7401_PeripheralExample/
```

## Your contacts at Soldered Engineering
For any project-related questions, please reach out to us here:

Soldered Engineering · https://engineering.soldered.com

E-mail: info@solderedelectronics.com

Soldered Electronics d.o.o., Vinkovačka cesta 68, 31000 Osijek, Croatia


## Project start date
Start date: August 2025

## About Soldered Engineering
[Soldered Engineering](https://engineering.soldered.com/) creates electronic products tailored to your desires, regardless of the industry you're in. All you need is an idea or specifications for the electronic product you want to develop, and we will turn it into a refined electronic product ready for production. Our services include designing printed circuit boards, housing design, bill of materials, assembly instructions, delivering a prototype and handling production - either within our [own facilities](https://manufacturing.soldered.com/) or through external manufacturing capacities.
