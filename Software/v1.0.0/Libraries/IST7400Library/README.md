# IST7400Library - E Ink Prism 3S Display TCON Wrapper

C++ wrapper around the **pre-compiled IST7401D SWTCON library** (v2.2.0) from E Ink / IST. Provides a class-based API for controlling up to 8 cascaded IST7401D timing controller ICs, managing the panel waveform LUT, drawing pixels, and performing display refreshes.

**SWTCON library © E Ink (TOC) / IST - see `src/librarySource/IST7400.h` for version history.**

## Source files

```
src/
├── IST7400Library.h            Class declaration, all configXxx setters, public API
├── IST7400Library.cpp          Implementation + embedded S2200LUT waveform (30 kB in .userFlash)
├── IST7400LibraryDataTypes.h   ConnectorTypeDef / SegmentTypeDef structs
├── IST7400LibraryWrapper.h     IST7400_Init_Library_Wrapper() + all GPIO bridge functions
└── librarySource/
    ├── IST7400.h               SWTCON library C API - function declarations, extern variables
    ├── EVK8inchWF25C.H         Waveform-related defines for the 8-inch EVK panel
    ├── libSWTCON_G1_M0_7400_B_V2.2.0.a    Pre-compiled library - Cortex-M0
    ├── libSWTCON_G1_M33_7400_B_V2.2.0.a   Pre-compiled library - Cortex-M33 (STM32H5)
    ├── libSWTCON_G1_M3_7400_B_V2.2.0.a    Pre-compiled library - Cortex-M3
    └── libSWTCON_G1_M4_7400_B_V2.2.0.a    Pre-compiled library - Cortex-M4
```

> **STM32H523RET uses the Cortex-M33 build:** `libSWTCON_G1_M33_7400_B_V2.2.0.a`

## Hardware

| Property | Value |
|----------|-------|
| IC | IST7401D (TCON for E Ink Prism 3S) |
| Cascaded ICs | 4 (IST1–IST4 on SOL7401) |
| Segments driven | 64 total (62 addressable) |
| Interface | Bit-banged SPI (GPIO - no hardware SPI required) |
| Timer | TIM15 at 10 MHz for precise delay timing |
| SOL7401 DATA pin | PA7 |
| SOL7401 SCK pin | PA5 |

## Usage

### Initialisation

```cpp
#include "IST7400Library.h"
#include "IST7400LibraryDataTypes.h"
// pinMappingDefine must be defined in pinMapping.c / pinMapping.h

IST7400 ist;

// 1. Configure GPIO pins BEFORE calling init()
ist.configSCLPin(IST7401_SPI_SCK_NT_GPIO_Port, IST7401_SPI_SCK_NT_Pin);  // PA5
ist.configSDAPin(IST7401_SPI_DATA_NT_GPIO_Port, IST7401_SPI_DATA_NT_Pin); // PA7
ist.configLEPin(IST7401_LE_GPIO_Port, IST7401_LE_Pin);                    // PC12
ist.configCOMPin(IST7401_COMMON_GPIO_Port, IST7401_COMMON_Pin);            // PC10
ist.configA0Pin(IST7401_A0_GPIO_Port, IST7401_A0_Pin);                    // PC11
ist.configPWRPin(POWER_EN_IST7401_GPIO_Port, POWER_EN_IST7401_Pin, false); // PC4
ist.configRstPin(IST7401_RESET_GPIO_Port, IST7401_RESET_Pin);              // PB14
ist.configCSPin(0, IST7401_SPI_CS1_GPIO_Port, IST7401_SPI_CS1_Pin);       // PC6
ist.configCSPin(1, IST7401_SPI_CS2_GPIO_Port, IST7401_SPI_CS2_Pin);       // PC7
ist.configCSPin(2, IST7401_SPI_CS3_GPIO_Port, IST7401_SPI_CS3_Pin);       // PC8
ist.configCSPin(3, IST7401_SPI_CS4_GPIO_Port, IST7401_SPI_CS4_Pin);       // PA12
ist.configBusyNPin(IST7401_BUSY_GPIO_Port, IST7401_BUSY_Pin);              // PB15

// 2. TIM15 must be running at 10 MHz before calling init()
//    (prescaler 9 in the .ioc: 100 MHz / 10 = 10 MHz)
//    HAL_TIM_Base_Start(&htim15);

// 3. Init library (number of cascaded ICs, timer handle)
ist.init(4, &htim15);

// 4. Load pin mapping (defined in pinMapping.c)
ist.configPinMaping(pinMappingDefine, 1);
```

### Drawing and refreshing

```cpp
// Draw pixel at coordinate (x, y) with color index and optional pipeline delay
ist.drawPixel(x, y, color, pipelineDelay);

// Trigger display refresh (false = power off TCON after refresh)
ist.display(false);
```

### Color indices (Soldered waveform, S2200LUT)

| Index | Color     | Index | Color     |
|-------|-----------|-------|-----------|
| 0     | White     | 5     | Green     |
| 1     | Pink      | 6     | Turquoise |
| 2     | Red       | 7     | Blue      |
| 3     | Orange    | 8     | Purple    |
| 4     | Yellow    | 9     | Black     |

## API overview

| Method | Description |
|--------|-------------|
| `init(n, timer)` | Initialise library - configure GPIOs, call SWTCON init, load waveform |
| `configPinMaping(mapping, n)` | Load panel connector pin mapping |
| `drawPixel(x, y, color, delay)` | Draw pixel at (x, y) using segment lookup table |
| `setSegmentColor(connector, seg, color, delay)` | Set color by raw connector/segment index |
| `display(keepPower)` | Power on (if needed), issue IST7400_Display, optionally power off |
| `powerOn()` | Power up all TCONs - reset, init boost, enable COM |
| `powerOff()` | Power down all TCONs - disable boost, clear all GPIO pins |
| `setWaveform(src, size)` | Overwrite S2200LUT in flash with a new waveform |
| `setWaveformChunked(chunk, size, isLast, dest, pageSize)` | Chunked waveform write (used over CAN) |
| `setWaveformChunkedDefault(chunk, size, isLast)` | Chunked write to default S2200LUT location |
| `setTemperatureSegment(n)` | Select waveform temperature zone (call after changing waveform) |
| `getTemperature(chipId)` | Read temperature from a TCON IC (not yet implemented) |
| `getInstance()` | Static accessor - returns pointer to singleton instance |

## Pin mapping

The panel wiring between IST7401D outputs and panel segments is described by `ConnectorTypeDef` arrays (defined in `pinMapping.c` / `pinMapping.h` in each firmware project). The 8×8 `segmentLookup` table in `IST7400Library.h` maps (x, y) coordinates to segment indices so that (0, 0) corresponds to the upper-left corner of the physical panel.

## STM32CubeIDE linker configuration

The waveform LUT (`S2200LUT`) is placed in a custom `.userFlash` section to keep it in a known flash sector. Add to the linker script:

```ld
.userFlash :
{
    KEEP(*(.userFlash))
} > FLASH
```

Heap must be large enough for the dynamic LUT allocation by SWTCON (minimum 32 kB recommended):
```asm
Heap_Size   EQU   0x8000
```

## Notes

- All `configXxx` setters must be called **before** `init()`.
- TIM15 must be started at **exactly 10 MHz** (`IST7400_TIMER_FREQ_HZ`) before calling `init()` - used for microsecond-precision delays. `init()` checks the timer clock and returns `false` on a mismatch.
- `display()` is a **blocking** call; it waits for the BUSYN signal to go high between operations.
- `IST7400LibraryWrapper.h` must be included in exactly **one** translation unit (already done in `IST7400Library.cpp`).
- The library maintains a singleton (`_myInstance`) to allow friend C-functions to access GPIO configurations without passing pointers through the pre-compiled library boundary.
