# SOL7401_DisplayExample

Standalone E Ink Prism 3S display demo for the SOL7401 EVK. Demonstrates initialising the IST7401D TCON driver, drawing pixels by coordinate, and triggering a display refresh. No CAN bus or external communication is required.

## What this example does

On power-up the firmware runs three display sequences in order, then enters an idle loop:

1. **Solid color fill** - all 64 segments set to color 5 (Green), display triggered.
2. **Sequential color cycle** - each segment assigned a color in the range 0–9 cyclically (`i % 10`), display triggered.
3. **Color with pipeline delay** - all segments set to color 7 (Blue) with an increasing pipeline delay `(x + y) * 50`, display triggered.

After these three steps the MCU sits in an empty `while(1)` loop. Reset the board to replay the sequence.

## Hardware requirements

- SOL7401 EVK board (STM32H523RET + IST7401D ×4)
- 8-inch E Ink Prism 3S panel connected via the panel connector (64 segments, 62 independently addressable)
- ST-Link V2/V3 or USB-C (BOOT0 bootloader) for flashing
- Optional: serial terminal on USART1 (115200, 8N1) for debug/error output

## Building and flashing

1. Open STM32CubeIDE.
2. **File → Import → Existing Projects into Workspace**, browse to this folder.
3. Build with `Ctrl+B`.
4. Flash via **Run → Debug** or by loading the `.hex` from `Debug/` in ST-Link Utility / STM32CubeProgrammer.
5. Alternatively, hold **BOOT0** + press **RESET** to enter UART bootloader, then program via USB-C at 115200 baud.

## Debug output

Connect a serial terminal to **USART1 TX (PA9)** at **115200 baud, 8N1** - accessible via the CP2102N on the USB-C port. Error messages (init failures) are printed here. Successful runs produce no serial output.

## Board ID

The default board ID is `0x0100`, stored in the last flash sector at `0x0801F800`. This is used by the CAN layer (present but inactive in this example).

## IST7400 library API

The `IST7400` class wraps the pre-compiled IST7401D library. All GPIO pins must be configured with the `configXxx` setters before calling `init()`.

### Initialisation sequence

```cpp
IST7400 ist;

// 1. Configure all GPIO pins (port + pin number from STM32 HAL)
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

// 2. Initialise library (TIM15 must be running at 10 MHz)
ist.init(4 /*cascaded ICs*/, &htim15);

// 3. Load pin mapping
ist.configPinMaping(pinMappingDefine, 1 /*connectors*/);
```

### Drawing and refreshing

```cpp
// Draw a pixel at (x, y) with color index and optional pipeline delay
ist.drawPixel(x, y, color, pipelineDelay);

// Trigger display refresh
// false = power off TCON after refresh
// true  = keep TCON powered after refresh
ist.display(false);
```

### Color indices (Soldered waveform)

| Index | Color     | Index | Color     |
|-------|-----------|-------|-----------|
| 0     | White     | 5     | Green     |
| 1     | Pink      | 6     | Turquoise |
| 2     | Red       | 7     | Blue      |
| 3     | Orange    | 8     | Purple    |
| 4     | Yellow    | 9     | Black     |

### Pipeline delay

The `pipelineDelay` parameter staggers the refresh timing of individual segments. Each step is approximately 20 ms. Passing `0` updates all segments simultaneously. Passing increasing values (e.g., `(x + y) * 50`) creates a ripple/wave effect across the panel.

### Additional methods

| Method | Description |
|--------|-------------|
| `powerOn()` | Power on all TCON ICs and reset them |
| `powerOff()` | Power off all TCON ICs (low-power state) |
| `setSegmentColor(connector, segment, color, delay)` | Set color by connector/segment index directly |
| `setWaveform(src, size)` | Overwrite the stored waveform LUT in flash |
| `setWaveformChunked(chunk, size, isLast)` | Write waveform in chunks (used over CAN) |
| `setTemperatureSegment(n)` | Select temperature zone from the waveform |
| `getTemperature(chipId)` | Read temperature (not yet implemented) |

## Pin mapping

The panel connector mapping is defined in [`Core/Src/pinMapping.c`](Core/Src/pinMapping.c). It maps 64 segments across 4 IST7401D ICs (IC 0–3), each driving 16 segments with 4 parallel outputs per segment.

The `drawPixel(x, y, ...)` function translates (x, y) coordinates through an 8×8 lookup table (`segmentLookup` in `IST7400Library.h`) to the corresponding segment index, then calls `setSegmentColor()`.

Coordinate system: (0, 0) is the upper-left corner of the panel.

> **Panel note:** The physical panel has 64 segments but only 62 are independently addressable - IST4 controls 14 segments (vs 16 for IST1–IST3), and two pairs of segments are electrically conjoined.

## Peripheral configuration

| Peripheral | Configuration | Purpose |
|------------|---------------|---------|
| TIM15 | Prescaler = 9 → 10 MHz tick (100 MHz APB2 timer clock) | IST7401D timing |
| SPI1 | Half-duplex, 4-bit, CPOL=0, CPHA=1 | IST7401D bit-bang |
| SPI2 | Full-duplex, 8-bit, CPOL=0, CPHA=1 | MicroSD (FatFS) |
| I2C1 | 7-bit, PB6/PB7 | BQ27441 fuel gauge |
| I2C3 | 7-bit, PA8/PC9 | M24C16 EEPROM |
| FDCAN2 | CAN-FD, BRS, 250 kbit/s nominal | CAN (inactive here) |
| USART1 | 115200, 8N1, PA9/PA10 | Debug printf (via CP2102N on USB-C) |
| USART2 | 115200, 8N1 | Spare UART |
