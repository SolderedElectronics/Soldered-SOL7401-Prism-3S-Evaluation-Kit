# Hardware

PCB design files and schematics for the SOL7401 Prism™ 3S Evaluation Board (EVK).

## Contents

Current hardware revision: **v2.0.0**. Design files are made in Altium Designer.

```
Hardware/
└── v2.0.0/
    ├── CAD/                                  Altium Designer project
    │   ├── PRISM 3S EVK.PrjPcb               Project file (open this)
    │   ├── PRISM 3S EVK *.SchDoc             Schematic sheets
    │   ├── PRISM 3S EVK PCB.PcbDoc           Board layout
    │   ├── PRISM 3S EVK Panel.PcbDoc         Production panel layout
    │   ├── PRISM 3S EVK *.PCBDwf             Draftsman drawings (placement, fabrication, mechanical)
    │   ├── IST7401 Development Board Job.OutJob   Output job
    │   ├── Project Logs for PRISM 3S EVK/    ECO log
    │   └── Project Outputs for PRISM 3S EVK/ Design rule check report
    ├── OUTPUTS/                              Fabrication outputs
    │   ├── Gerber Files/                     Gerber and drill files (panel)
    │   ├── PRISM 3S EVK Gerber_panel.zip     Zipped Gerber set for the PCB manufacturer
    │   ├── PRISM 3S EVK_Schematics.PDF       Full board schematic
    │   ├── PRISM 3S EVK_BOM.xlsx             Bill of materials
    │   ├── PRISM 3S EVK_3D.step              3D model of the assembled board
    │   ├── PRISM 3S EVK_Component-placement.PDF
    │   ├── PRISM 3S EVK_Fabrication-drawings.PDF
    │   └── PRISM 3S EVK_Mechanical-drawings.PDF
    └── PCBA/                                 Assembly package
        ├── PRISM 3S EVK_BOM.xlsx             Bill of materials
        ├── PRISM 3S EVK_Pick and place TOP.csv
        ├── PRISM 3S EVK_Pick and place BOTTOM.csv
        ├── PRISM 3S EVK_Component-placement.PDF
        └── PRISM 3S EVK_Mechanical-drawings.PDF
```

## Board overview

| Property | Value |
|----------|-------|
| Board name | SOL7401 Prism™ 3S Evaluation Board (EVK) |
| MCU | STM32H523RET (ARM Cortex-M33, 250 MHz) |
| Display interface | IST7401D ×4 (bit-banged SPI, TIM15 timing) |
| CAN | FDCAN2, 250 kbit/s, 5-pin JST-PH |
| USB | USB-C via CP2102N → USART1 (programming + debug) |
| SWD | 4-pin header: SWCLK=PA14, SWDIO=PA13 |
| Battery charger | BQ25306RTER, max 4.18 V / 1.8 A |
| Fuel gauge | BQ27441DRZR-G1A (I2C1, PB6/PB7) |
| EEPROM | M24C16-RMN6TP, 2 kB (I2C3, PA8/PC9) |
| MicroSD | SPI2 via FatFS |
| Power input | USB-C, CAN connector, or 3.6 V Li-Ion battery |

## Schematics

See [`v2.0.0/OUTPUTS/PRISM 3S EVK_Schematics.PDF`](v2.0.0/OUTPUTS/PRISM%203S%20EVK_Schematics.PDF) for the complete board schematic including all net names, component references, and connector pinouts.

## Manufacturing

- **PCB fabrication:** send `v2.0.0/OUTPUTS/PRISM 3S EVK Gerber_panel.zip` together with the fabrication drawings.
- **Assembly:** use the files in `v2.0.0/PCBA/` (BOM, pick-and-place for top and bottom side, placement drawing).
