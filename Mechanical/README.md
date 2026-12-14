# Mechanical

Enclosure and mounting files for the SOL7401 Prism™ 3S Evaluation Board (EVK).

## Contents

```
Mechanical/
└── Enclosure STL Files/
    ├── PRISM3S_EVK_production_Board_holder.stl       PCB mounting bracket
    ├── PRISM3S_EVK_production_Panel_holder_bottom.stl  Bottom frame for 8-inch panel
    └── PRISM3S_EVK_production_Panel_holder_top.stl     Top frame for 8-inch panel
```

## Parts

| File | Description |
|------|-------------|
| `PRISM3S_EVK_production_Board_holder.stl` | Bracket that holds the SOL7401 PCB in the enclosure |
| `PRISM3S_EVK_production_Panel_holder_bottom.stl` | Bottom half of the frame holding the 8-inch E Ink Prism 3S panel |
| `PRISM3S_EVK_production_Panel_holder_top.stl` | Top half of the frame holding the 8-inch E Ink Prism 3S panel |

## Printing

All parts are designed for FDM 3D printing. Recommended settings:

| Parameter | Value |
|-----------|-------|
| Material | PLA or PETG |
| Layer height | 0.2 mm |
| Infill | 20–40 % |
| Supports | As needed (check part orientation) |

## Assembly

1. Print all three parts.
2. Mount the PCB into `Board_holder`.
3. Place the panel between `Panel_holder_bottom` and `Panel_holder_top`.
4. Connect the panel flex cable to the board before closing the panel frame.
