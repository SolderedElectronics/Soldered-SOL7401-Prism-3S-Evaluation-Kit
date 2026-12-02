# SOL7401_CANExample

CAN-FD master/slave display control demo for the SOL7401 EVK. Multiple boards running this firmware form a network where one board acts as master (sending draw and display commands) and any number of slave boards receive commands and drive their attached 8-inch E Ink Prism 3S panels.

## What this example does

The board role (master or slave) is determined at startup by reading the **MASTER/SLAVE switch** (GPIO_MASTER_SLAVE, PA4 - HIGH = master, LOW = slave).

### Slave behaviour

The slave initialises its IST7401D display driver, starts the CAN stack, and enters an infinite loop calling `can.process()`. All display operations are driven entirely by commands received over the CAN bus:

| Command received | Action |
|-----------------|--------|
| `Ping` | Blink LED1 briefly, send Pong back |
| `DrawPixel` | Call `ist.drawPixel(x, y, color, delay)` |
| `Display` | Call `ist.display(false)` |
| `SetBoardID` | Write new ID to flash, update CAN node ID |
| `PowerOn` | Call `ist.powerOn()`, then ping master |
| `Waveform` | Write waveform chunk to flash |
| `ColorAndDelay` | Call `ist.setSegmentColor(...)` for each segment |

### Master behaviour

The master initialises the CAN stack and then runs one of four built-in example functions (select by uncommenting in `main.cpp`):

| Function | Description |
|----------|-------------|
| `example1_PingSlave(slaveAddr)` | Send 50 pings to a slave, confirm it responds |
| `example2_ChangeBoardIdAndPing(oldId, newId)` | Change a slave's ID in its flash, then ping the new address |
| `example3_DrawToSlaveAndDisplay(slaveId)` | Draw an 8×8 pattern on a slave and trigger refresh |
| `example4_SynchronizedPowerOnAndDisplay(ids, keepPower)` | Power on multiple slaves simultaneously, then display on all |

By default the master draws an 8×8 color pattern on its own local display using `ist.drawPixel` (`i % 6`), then enters the main loop processing CAN.

## Hardware requirements

- Two or more SOL7401 EVK boards
- CAN bus wired via the **5-pin JST-PH connector** on each board (carries CAN_H, CAN_L, power, GND, GPIO_SYNC)
- 120 Ω termination: close **JP1** and **JP3** on both end-boards
- For loopback/daisy-chain topology: close **JP4** and **JP5**
- ST-Link V2/V3 or USB-C for flashing
- Optional: serial terminal on USART1 (115200, 8N1) for debug output

## Board ID assignment

Each board has a 32-bit ID stored in the last flash sector (`0x0801F800`):

| Board | Default `BOARD_ID` macro | Role |
|-------|--------------------------|------|
| Master | `0x0100` | Fixed CAN identifier; sends commands |
| Slave | `0x0200` | Receives and executes commands |

- The master always uses CAN ID `0x100`.
- Slave IDs must be in the range `0x0200`–`0x07FF`.
- When deploying multiple slave boards, change `BOARD_ID` in each project before first flash, or reassign IDs remotely using `example2_ChangeBoardIdAndPing`.

## Building and flashing

1. Open STM32CubeIDE.
2. **File → Import → Existing Projects into Workspace**, browse to this folder.
3. Build with `Ctrl+B`.
4. Flash via **Run → Debug** or load the `.hex` from `Debug/` in STM32CubeProgrammer.
5. Set the MASTER/SLAVE switch (PA4) HIGH on one board (master) and LOW on all others (slaves) before powering up.

## Debug output

Connect a serial terminal to **USART1 TX (PA9)** at **115200 baud, 8N1** - accessible via the CP2102N on the USB-C port.

Example master output:
```
Board ID is 0x0100
Board configured as MASTER.
Hello from STM32H523RET Local Board ID=0x0100!
```

Example slave output:
```
Board ID is 0x0200
Board configured as SLAVE.
Hello from STM32H523RET Local Board ID=0x0200!
```

## GPIO_SYNC

`GPIO_SYNC` (PB10) is driven HIGH by the master at startup. It can be used to generate a hardware interrupt on slave boards for time-critical synchronized panel updates - for example, triggering all boards to refresh their panels at precisely the same moment without CAN latency.

## CAN protocol

### Physical layer

| Parameter | Value |
|-----------|-------|
| Peripheral | FDCAN2 (PB12 RX / PB13 TX) |
| Frame format | CAN-FD with bit rate switching (BRS) |
| Nominal baud rate | 250 kbit/s |
| Maximum payload | 64 bytes |
| Filter | Standard ID range `0x100`–`0x7FF` accepted |
| Auto-retransmission | Enabled |
| Termination | JP1 / JP3 (close at bus ends) |

### Message structure

Every message has a fixed 6-byte header:

```
Byte 0:    ECANMessageType (0x01 = Request, 0x02 = Response)
Bytes 1–4: Target board ID (uint32, little-endian). 0x00000000 = broadcast.
Byte 5:    EMessageType (action code)
Bytes 6+:  Payload (action-specific)
```

### Message types (EMessageType)

| Value | Name | Direction | Payload |
|-------|------|-----------|---------|
| 0x01 | ColorAndDelay | M→S | Array of `Segment` structs (hexagon, segment, color, delay) |
| 0x02 | Waveform | M→S | Chunk: `[chunkLen][isLast][data...]` |
| 0x03 | Ping / Pong | Both | None (ping = Request, pong = Response) |
| 0x04 | Display | M→S | None |
| 0x05 | SetBoardID | M→S | `int16_t newID` |
| 0x06 | DrawPixel | M→S | `[x][y][color][delayLow][delayHigh]` |
| 0x07 | PowerOn | M→S | `[keepPower]` |

Responses echo the message type and carry an `EResult` byte (`0x01` = success, `0x02` = failure).

### CANProtocol API

```cpp
// Master setup
CANProtocol can(&hfdcan2);
can.setMasterCallback(onMasterResponse);
can.setBoardID(0x0100);
can.start();

// Slave setup
can.setSlaveCallbacks(pingCB, displayCB, setSegmentCB, waveFormCB,
                      newBoardIDCB, drawPixelCB, powerOnCB);
can.start();

// Call regularly in while(1)
can.process();

// Master commands
can.ping(slaveId);
can.display(slaveId);
can.sendDrawPixel(x, y, color, delay, slaveId);
can.sendSegmentsData(segments, slaveId);
can.sendWaveform(waveformSpan, slaveId);
can.sendNewBoardID(oldId, newId);
can.synchronizedPowerOn({id1, id2}, keepPower, timeoutMs);
```

### Required ISR callbacks in main.cpp

```cpp
// RX interrupt - push messages into internal queue
void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef* hfdcan, uint32_t RxFifo0ITs) {
    if (RxFifo0ITs & FDCAN_IT_RX_FIFO0_NEW_MESSAGE)
        while (HAL_FDCAN_GetRxFifoFillLevel(hfdcan, FDCAN_RX_FIFO0) > 0)
            can.onMessageReceived();
}

// TX complete - unblock next send
void HAL_FDCAN_TxFifoEmptyCallback(FDCAN_HandleTypeDef* hfdcan) {
    can.onTransmissionDone();
}

// Bus-off recovery
void HAL_FDCAN_ErrorStatusCallback(FDCAN_HandleTypeDef* hfdcan, uint32_t ErrorStatusITs) {
    if (ErrorStatusITs == FDCAN_IT_BUS_OFF) {
        HAL_FDCAN_Stop(hfdcan);
        HAL_FDCAN_Start(hfdcan);
    }
}
```

## Peripheral configuration

| Peripheral | Configuration | Purpose |
|------------|---------------|---------|
| TIM15 | Prescaler = 9 → 10 MHz tick (100 MHz APB2 timer clock) | IST7401D timing |
| FDCAN2 | CAN-FD, BRS, 250 kbit/s nominal, PB12/PB13 | CAN bus |
| I2C1 | 7-bit, PB6/PB7 | BQ27441 fuel gauge |
| I2C3 | 7-bit, PA8/PC9 | M24C16 EEPROM |
| SPI1 | Half-duplex, 4-bit | IST7401D bit-bang |
| SPI2 | Full-duplex, 4-bit | MicroSD |
| USART1 | 115200, 8N1, PA9/PA10 | Debug printf (via CP2102N on USB-C) |
| USART2 | 115200, 8N1 | Spare UART |

## IST7401D display driver

Refer to the [SOL7401_DisplayExample README](../SOL7401_DisplayExample/README.md) for full IST7401D library API documentation, color indices, pin assignments, and pin mapping details. The driver is identical in both projects.
