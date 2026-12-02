# SOL7401_PeripheralExample

Standalone demo showing how to talk to the SOL7401 EVK's onboard peripherals: the BQ27441 fuel gauge, M24C16 EEPROM, and microSD card. No display or CAN activity - this project is a reference for the non-display subsystems. See [SOL7401_DisplayExample](../SOL7401_DisplayExample/README.md) for the IST7401D panel driver and [SOL7401_CANExample](../SOL7401_CANExample/README.md) for the CAN protocol.

## What this example does

On boot, `main()` runs three examples in sequence, printing results over USART1, then idles blinking `DEBUG_LED1`:

1. **BQ27441 fuel gauge** (`bq27441Example.cpp`) - inits the gauge on I2C1 at address `0x55`, reads and prints battery voltage, average current, and remaining capacity.
2. **M24C16 EEPROM** (`EEPROMExample.cpp`) - powers the EEPROM (`POWER_EN_EEPROM`), writes/reads a single byte at `0x0100`, then writes/reads a multi-byte string at `0x0200` using the page-split `write()`, verifying both round-trips.
3. **MicroSD card** (`SDCardExample.cpp`) - powers the SD socket (`POWER_EN_MICROSD`), mounts FatFS, reads the card's CSD/CID registers (capacity, serial number, manufacture date), writes a test file, reads it back, and verifies the content.

Each example prints `SUCCESS`/`MISMATCH` or `PASSED`/error details to the serial console, so this project doubles as a quick hardware sanity check.

## Hardware requirements

- SOL7401 EVK board
- Battery connected (for the BQ27441 example to report meaningful readings)
- MicroSD card inserted (FAT-formatted) for the SD card example
- ST-Link V2/V3 or USB-C (BOOT0 bootloader) for flashing
- Serial terminal on USART1 (115200, 8N1) to see example output

## Building and flashing

1. Open STM32CubeIDE.
2. **File → Import → Existing Projects into Workspace**, browse to this folder.
3. Build with `Ctrl+B`.
4. Flash via **Run → Debug** or load the `.hex` from `Debug/` in STM32CubeProgrammer.

## Debug output

Connect a serial terminal to **USART1 TX (PA9)** at **115200 baud, 8N1** - accessible via the CP2102N on the USB-C port. Example output:

```
========================================
 SOL7401 Peripheral Example
 BQ27441 Fuel Gauge | EEPROM | MicroSD
========================================

=== Running BQ27441 Fuel Gauge Example ===
Battery Status:
  Voltage: 3856 mV
  Current: -120 mA
  Remaining Capacity: 980 mAh
=== BQ27441 Fuel Gauge Example Completed ===

=== Running EEPROM (M24C16) Example ===
...
  Comparison successful! Data matches perfectly.
=== EEPROM Example Completed ===

=== Running SD Card Example ===
...
  SD Card read/write test PASSED!
=== SD Card Example Completed ===

All peripheral examples finished.
```

## Peripheral configuration

| Peripheral | Configuration | Purpose |
|------------|---------------|---------|
| I2C1 | 7-bit, PB6/PB7 | BQ27441 fuel gauge |
| I2C3 | 7-bit, PA8/PC9 | M24C16 EEPROM |
| SPI2 | Full-duplex, PB13/PB14/PB15 + CS | MicroSD (FatFS) |
| USART1 | 115200, 8N1, PA9/PA10 | Debug printf (via CP2102N on USB-C) |
| FDCAN2, SPI1, TIM15 | Initialised but unused | Reserved (shared MCU config with the other example projects) |

## API reference

For the full driver APIs used here, see the corresponding library READMEs:

- [BQ27441](../../../Libraries/BQ27441/README.md)
- [EEPROM](../../../Libraries/EEPROM/README.md)

The SD card example uses FatFS directly (`f_mount`, `f_open`, `f_write`, `f_read`) plus low-level card commands (`user_send_cmd`, `user_rcvr_datablock`) from `FATFS/Target/user_diskio_spi.h`.
