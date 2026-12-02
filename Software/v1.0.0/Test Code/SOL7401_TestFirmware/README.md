# SOL7401_TestFirmware

Manufacturing QA firmware for the SOL7401 Prism 3S EVK. Exercises all onboard peripherals and prints PASS/FAIL results over USART1 at 115200 baud.

For test procedures, expected results, and operator instructions see:

> **[Soldered_SOL7401_Datasheet.pdf](../../../../Documents/Soldered_SOL7401_Datasheet.pdf)**

For build and upload instructions see the [Test Code README](../README.md).

## Peripherals tested

- IST7401D display drivers (full panel refresh)
- BQ27441 fuel gauge (I2C read/write)
- M24C16 EEPROM (I2C write / read / verify)
- MicroSD card (FatFS mount, file write/read)
- Debug LEDs and buttons
