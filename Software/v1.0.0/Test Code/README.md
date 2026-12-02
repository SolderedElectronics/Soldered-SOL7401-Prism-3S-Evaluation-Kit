# Test Code - SOL7401_TestFirmware

Manufacturing QA test firmware for the SOL7401 EVK. Used during production to verify all onboard peripherals are functioning correctly before shipment.

## Contents

- `SOL7401_TestFirmware/` - STM32CubeIDE project with full test firmware source

For detailed test procedures, expected results, and operator instructions, refer to the official documentation:

> **[Soldered_SOL7401_Datasheet.pdf](../../../Documents/Soldered_SOL7401_Datasheet.pdf)**

For a simpler, standalone reference on driving the BQ27441 fuel gauge, EEPROM, and microSD card individually (outside the full QA sequence), see [SOL7401_PeripheralExample](../Main%20code/Source%20Code/SOL7401_PeripheralExample/README.md).

## What is tested

The test firmware exercises all key onboard peripherals:

| Peripheral | Test |
|------------|------|
| IST7401D display drivers | Full panel refresh with known color pattern |
| BQ27441 fuel gauge | I2C communication, state-of-charge readout |
| M24C16 EEPROM | I2C write / read / verify |
| MicroSD card | SPI mount, file write and read via FatFS |
| Debug LEDs | Toggle LED1 and LED2 |
| Debug buttons | Read BTN1 and BTN2 state |
| UART | Output test results at 115200 baud on USART1 |

## Getting started

**Requirements:**
- STM32CubeIDE 1.16 or later
- ST-Link V2 or V3 programmer (or USB-C with UART bootloader)
- Serial terminal at 115200 baud, 8N1

**Steps:**
1. Import `SOL7401_TestFirmware/` as an existing project in STM32CubeIDE.
2. Build and flash to the target board.
3. Connect a serial terminal to USART1 (115200, 8N1) and observe test pass/fail output.
4. Alternatively, flash the prebuilt `.hex` from `Main code/Code Build/` using ST-Link Utility or STM32CubeProgrammer.

## Code upload

### Via ST-Link (SWD)

1. Connect ST-Link to the PROGRAMMING / DEBUG header:
   - SWCLK → PA14
   - SWDIO → PA13
   - 3.3 V and GND
2. In STM32CubeIDE: **Run → Run** or **Run → Debug**.
3. Alternatively, use STM32CubeProgrammer: load `.hex`, click **Program**.

### Via USB-C (UART bootloader)

1. Hold **BOOT0** button while pressing **RESET** to enter bootloader mode.
2. Use STM32CubeProgrammer with UART connection at 115200 baud.
3. Load the `.hex` and program.
4. Press **RESET** to exit bootloader and run the firmware.

## Test procedure summary

For full detailed instructions see the document referenced above. Brief summary:

1. Power the board via USB-C.
2. Flash the test firmware.
3. Open a serial terminal on USART1 (115200, 8N1).
4. Board runs tests automatically on boot; each result is printed as PASS or FAIL.
5. Inspect the panel for a correct color display pattern.

> **Note:** Refer to `Soldered_SOL7401_Datasheet.pdf` for complete pass/fail criteria, expected visual output, and any operator actions required.
