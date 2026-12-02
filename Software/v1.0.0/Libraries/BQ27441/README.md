# BQ27441 - Li-Ion Fuel Gauge Library

C++ driver for the **Texas Instruments BQ27441DRZR-G1A** single-cell Li-Ion battery fuel gauge. Provides voltage, current, capacity, state-of-charge (SoC), state-of-health (SoH), and temperature readings over I2C.

**License:** Apache 2.0 (see file headers)

## Source files

```
src/
├── bq27441.h               Class declaration, enums, public API
├── bq27441_definitions.h   Register addresses, command codes, bit masks
└── bq27441.cpp             Implementation
```

## Hardware

| Property | Value |
|----------|-------|
| IC | BQ27441DRZR-G1A |
| Interface | I2C |
| Default address | 0x55 |
| SOL7401 connection | I2C1 - PB6 (SCL) / PB7 (SDA) |

## Usage

```cpp
#include "bq27441.h"

// Instantiate with I2C handle (default address 0x55)
BQ27441 fuel(&hi2c1);

// Initialise - returns false if device not found on I2C bus
if (!fuel.init()) {
    // handle error
}

// Read measurements
uint16_t voltage_mV  = fuel.readVoltage();
int16_t  current_mA  = fuel.readCurrent();       // positive = charging
uint16_t soc_pct     = fuel.readSoc();           // 0–100 %
uint16_t remain_mAh  = fuel.readCapacity();
uint16_t temp_C      = fuel.readTemperature();
uint8_t  soh_pct     = fuel.readSoh();
```

## API overview

### Measurements

| Method | Returns |
|--------|---------|
| `readVoltage()` | Battery voltage (mV) |
| `readCurrent(type)` | Current (mA) - Avg / Stby / Max |
| `readCapacity(type)` | Capacity (mAh) - Remain / Full / Avail / Design / etc. |
| `readPower()` | Average power (mW) |
| `readSoc(type)` | State of charge (%) - Filtered / Unfiltered |
| `readSoh(type)` | State of health (%) or status bits |
| `readTemperature(type)` | Temperature (°C) - Battery or Internal |

### Configuration (call after `enterConfig(true)` / before `exitConfig(true)`)

| Method | Description |
|--------|-------------|
| `setCapacity(mAh)` | Design capacity |
| `setDesignEnergy(mWh)` | Design energy |
| `setTerminateVoltageMin(mV)` | Minimum operational voltage |
| `setChargeVChgTermination(mV)` | Charge termination voltage |
| `setTaperRateTime(0.1hr)` | Taper rate time |
| `setHibernateCurrent(mA)` | Hibernate entry current |

### Control

| Method | Description |
|--------|-------------|
| `enterConfig(true)` | Enter configuration update mode |
| `exitConfig(true)` | Exit configuration update mode (with resimulation) |
| `softReset()` | Soft reset |
| `fullReset()` | Full factory reset |
| `setHibernate()` / `clearHibernate()` | Hibernate mode control |

## Notes

- `enterConfig` / `exitConfig` must bracket any `setXxx` configuration calls.
- The BQ27441 automatically compensates for battery aging, temperature, and self-discharge, no manual calibration needed.
- Call `init()` at startup; it verifies the device ID (`0x0421`) before use.
