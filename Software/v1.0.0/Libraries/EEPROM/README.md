# EEPROM - M24C16 I2C EEPROM Library

C++ driver for the **STMicroelectronics M24C16-RMN6TP** 16-Kbit (2 kB) I2C EEPROM. Handles the M24C16's non-standard device addressing (where the upper 3 bits of the memory address are encoded into the I2C device select code), page-aligned writes, and internal write-cycle polling.

## Source files

```
src/
├── eeprom.h    Class declaration (M24C16_EEPROM), public API, Result enum
└── eeprom.cpp  Implementation - address decoding, page-split write, polling
```

## Hardware

| Property | Value |
|----------|-------|
| IC | M24C16-RMN6TP |
| Memory size | 2 kB (2048 bytes, addresses 0x000–0x7FF) |
| Page size | 16 bytes |
| Interface | I2C (base device address 0xA0) |
| SOL7401 connection | I2C3 - PA8 (SCL) / PC9 (SDA) |
| Write cycle time | ≤ 5 ms |

## Usage

```cpp
#include "eeprom.h"

// Instantiate with I2C handle
M24C16_EEPROM eeprom(&hi2c3);

// Write a single byte
eeprom.writeByte(0x000, 0xAB);

// Write multiple bytes (automatically handles page boundaries)
uint8_t data[] = {0x01, 0x02, 0x03, 0x04};
eeprom.write(0x010, data, sizeof(data));

// Read a single byte
uint8_t val;
eeprom.readByte(0x000, &val);

// Read multiple bytes
uint8_t buf[16];
eeprom.read(0x010, buf, sizeof(buf));

// Check if EEPROM is ready (not in internal write cycle)
if (eeprom.isReady()) { /* safe to write */ }
```

## API reference

| Method | Description |
|--------|-------------|
| `writeByte(addr, data, timeout)` | Write one byte at `addr` |
| `write(addr, data, size, timeout)` | Write `size` bytes starting at `addr` - splits across pages automatically |
| `readByte(addr, &data, timeout)` | Read one byte from `addr` |
| `read(addr, buf, size, timeout)` | Read `size` bytes starting at `addr` |
| `isReady(timeout)` | Poll ACK - returns `true` when EEPROM is not busy |
| `isReady(memAddr, timeout)` | Poll ACK for the device page that contains `memAddr` |
| `waitReady(timeout)` | Block until EEPROM ready, returns `Result::Success` or `Result::Timeout` |

### Result codes

| Code | Meaning |
|------|---------|
| `Success` | Operation completed |
| `Error` | I2C NAK or null pointer |
| `Timeout` | HAL I2C timeout |
| `Busy` | Device busy (write cycle not complete) |
| `InvalidAddress` | Address ≥ 2048 |
| `InvalidSize` | Size = 0 |

## Notes

- The M24C16 encodes address bits A10:A8 into the I2C device select byte, not the memory address byte. This driver handles the encoding transparently.
- `write()` automatically splits data that crosses 16-byte page boundaries and polls for ACK between pages.
- Maximum write time is 5 ms per page; `waitReady()` uses polling with a configurable timeout.
- If multiple M24C16 chips share the I2C bus, pass `deviceAddressOffset` (0–7) to the constructor.
