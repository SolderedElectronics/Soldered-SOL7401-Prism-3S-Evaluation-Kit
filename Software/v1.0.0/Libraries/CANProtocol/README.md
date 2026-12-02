# CANProtocol - CAN-FD Master/Slave Library

C++ implementation of the SOL7401 CAN-FD master/slave communication protocol. Enables one master board to control multiple slave boards over a CAN bus - sending draw, display, waveform, and power commands.

## Source files

```
src/
├── can.h       Class declaration, enums (EMessageType, EResult), Segment struct, public API
├── can.cpp     Protocol implementation - message packing, FIFO management, callbacks
└── span.h      std::span polyfill for C++ < C++20 (included by can.h)
```

## Hardware

| Property | Value |
|----------|-------|
| Peripheral | FDCAN2 |
| SOL7401 pins | PB12 (RX) / PB13 (TX) |
| Nominal baud rate | 250 kbit/s |
| Frame format | CAN-FD with bit rate switching (BRS) |
| Max payload | 64 bytes |
| Connector | 5-pin JST-PH (CAN_H, CAN_L, power, GND, GPIO_SYNC) |
| Termination | 120 Ω at each bus end (JP1 / JP3 on SOL7401) |

## Usage

### Master

```cpp
#include "can.h"

CANProtocol can(&hfdcan2);

// Optional: receive result notifications from slaves
can.setMasterCallback([](uint32_t id, CANProtocol::EMessageType type, CANProtocol::EResult result) {
    printf("Response from 0x%04lx: type=%u result=%u\r\n", id, (unsigned)type, (unsigned)result);
});

can.setBoardID(0x0100);  // master is always 0x100
can.start();

// Send commands to a slave at address 0x0200
can.ping(0x0200);
can.sendDrawPixel(3, 4, 7, 0, 0x0200);   // x, y, color, pipelineDelay, targetId
can.display(0x0200);

// Call in while(1) loop to process incoming responses
can.process();
```

### Slave

```cpp
#include "can.h"
extern IST7400 ist;

CANProtocol can(&hfdcan2);

can.setSlaveCallbacks(
    [](uint32_t sender) { /* ping received - blink LED */ },
    std::bind(&IST7400::display,          &ist, std::placeholders::_1),
    std::bind(&IST7400::setSegmentColor,  &ist, std::placeholders::_1, std::placeholders::_2,
                                               std::placeholders::_3, std::placeholders::_4),
    std::bind(&IST7400::setWaveformChunkedDefault, &ist,
              std::placeholders::_1, std::placeholders::_2, std::placeholders::_3),
    [](uint32_t newId) -> bool { /* write newId to flash */ return true; },
    std::bind(&IST7400::drawPixel, &ist,  std::placeholders::_1, std::placeholders::_2,
                                          std::placeholders::_3, std::placeholders::_4),
    [](bool) -> bool { return IST7400::getInstance()->powerOn(); }
);

can.setBoardID(0x0200);
can.start();

while (1) { can.process(); }
```

### Required ISR hooks (must be in main.cpp)

```cpp
// Feed messages into queue from RX interrupt
void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef* hfdcan, uint32_t RxFifo0ITs) {
    if (RxFifo0ITs & FDCAN_IT_RX_FIFO0_NEW_MESSAGE)
        while (HAL_FDCAN_GetRxFifoFillLevel(hfdcan, FDCAN_RX_FIFO0) > 0)
            can.onMessageReceived();
}
// Unblock next TX when FIFO empties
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

## Master API

| Method | Description |
|--------|-------------|
| `start()` | Configure FDCAN filters, enable notifications, start peripheral |
| `process()` | Drain hardware FIFO and dispatch queued messages - call in main loop |
| `ping(boardId)` | Send PING, expect PONG response |
| `display(boardId)` | Trigger panel refresh on target board |
| `sendDrawPixel(x, y, color, delay, boardId)` | Draw single pixel on target board |
| `sendSegmentsData(segments, boardId)` | Set color/delay for multiple segments (auto-chunked) |
| `sendWaveform(span, boardId)` | Upload waveform data (auto-chunked) |
| `sendNewBoardID(oldId, newId)` | Reassign CAN ID of a slave board |
| `synchronizedPowerOn(ids, keepPower, timeoutMs)` | Power on multiple slaves, wait for all to respond |
| `setBoardID(id)` / `getBoardID()` | Set / read this node's CAN identifier |
| `setMasterCallback(fn)` | Receive result notifications from slaves |

## Message types (EMessageType)

| Value | Name | Direction |
|-------|------|-----------|
| 0x01 | ColorAndDelay | M→S |
| 0x02 | Waveform | M→S |
| 0x03 | Ping / Pong | Both |
| 0x04 | Display | M→S |
| 0x05 | SetBoardID | M→S |
| 0x06 | DrawPixel | M→S |
| 0x07 | PowerOn | M→S |

## Notes

- `span.h` provides `std::span` for C++17 targets (STM32CubeIDE default); on C++20 it falls through to `<span>`.
- Board ID `0x0` in any command is a **broadcast** - all slaves will process it.
- Board ID `0x0100` is reserved for the master.
- Valid slave ID range: `0x0200`–`0x07FF`.
