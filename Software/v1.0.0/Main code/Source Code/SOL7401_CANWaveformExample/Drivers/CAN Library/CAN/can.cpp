#include "can.h"
#include <cstring>

namespace
{
    void writeUInt32(span buf, uint32_t value)
    {
        uint8_t* arr = (uint8_t*)&value;

        for (uint8_t i = 0; i < sizeof(value); ++i)
            buf[i] = arr[i];
    }

    void writeInt16(span buf, int16_t value)
    {
        uint8_t* arr = (uint8_t*)&value;

        for (uint8_t i = 0; i < sizeof(value); ++i)
            buf[i] = arr[i];
    }

    uint32_t readUInt32(const cspan& buf)
    {
        uint32_t result = 0;
        uint8_t* arr = (uint8_t*)&result;

        for (uint8_t i = 0; i < sizeof(result); ++i)
            arr[i] = buf[i];

        return result;
    }

    constexpr const uint8_t c_headerSize = sizeof(CANProtocol::ECANMessageType) + sizeof(CANProtocol::EMessageType) + sizeof(uint32_t);

    // CAN-FD data field sizes, index = DLC code (FDCAN_DLC_BYTES_x is the same index on STM32H5).
    constexpr const uint8_t c_fdLengths[16] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 12, 16, 20, 24, 32, 48, 64};

    // Smallest DLC code that fits len bytes.
    uint32_t lengthToDLC(size_t len)
    {
        for (uint32_t i = 0; i < 16; ++i)
            if (c_fdLengths[i] >= len)
                return i;
        return 15;
    }

    // Header of one acked waveform frame after the common header: transfer ID, seq (LE16), len, isLast.
    constexpr const uint8_t c_waveAckedHdr = sizeof(uint8_t) + sizeof(uint16_t) + sizeof(uint8_t) + sizeof(bool);
}

/**
 * @brief   Constructor for CANProtocol class.
 * 
 * @param   FDCAN_HandleTypeDef* can
 *          Pointer to FDCAN handler.
 */
CANProtocol::CANProtocol(FDCAN_HandleTypeDef* can)
    : m_fdCAN(can),
      m_buffer(),
      m_messages(),
      m_chunksNum(0),
      m_txFifoReady(true),
      m_txHeader(),
      m_pingCB([](uint32_t){}),
      m_displayCB([](bool){return false;}),
      m_setSegmentCB([](int8_t, int8_t, uint8_t, uint16_t){}),
      m_waveFormCB([](const uint8_t*,uint32_t,bool){}),
      m_commonCB([](uint32_t, EMessageType, EResult){}),
      m_newBoardIDCB([](uint32_t){return false;}),
      m_drawPixelCB([](uint8_t, uint8_t, uint8_t, uint16_t){return false;}),
      m_powerOnCB([](bool){return false;}),
      m_waitingPowerOnBoards(),
      m_powerOnSyncActive(false),
      m_waveTxId(0),
      m_waveAckSeen(false),
      m_waveNackSeen(false),
      m_waveAckNext(0),
      m_waveNackNext(0),
      m_waveRxActive(false),
      m_waveRxId(0),
      m_waveRxNext(0),
      m_displayTimedCB([](uint8_t, DisplayTiming&){ return false; }),
      m_displayTimedSeen(false),
      m_displayTimedResult(EResult::eFailure),
      m_displayTiming()
{
      m_txHeader.Identifier          = 0x0;
      m_txHeader.IdType              = FDCAN_STANDARD_ID;
      m_txHeader.TxFrameType         = FDCAN_DATA_FRAME;
      m_txHeader.DataLength          = FDCAN_DLC_BYTES_64;
      m_txHeader.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
      m_txHeader.BitRateSwitch       = FDCAN_BRS_ON;
      m_txHeader.FDFormat            = FDCAN_FD_CAN;
      m_txHeader.TxEventFifoControl  = FDCAN_NO_TX_EVENTS;
      m_txHeader.MessageMarker       = 0;
}

bool CANProtocol::sendMessage(const cspan& msg)
{
    if (msg.size() > CAN_MESSAGE_LENGTH)
        return false;

    // Busy-wait for the previous frame (was HAL_Delay(1) per poll, which added 1-2 ms per frame).
    uint32_t start = HAL_GetTick();
    while (!m_txFifoReady)
    {
        if (HAL_GetTick() - start >= 100UL)
            return false;
    }

    // Send only as many bytes as the message needs (rounded up to a valid CAN-FD length).
    // Copy into a zero-padded frame so the HAL never reads past the caller's buffer.
    const uint32_t dlc = lengthToDLC(msg.size());
    Buffer frame{};
    std::memcpy(frame.data(), msg.data(), msg.size());
    m_txHeader.DataLength = dlc;

    m_txFifoReady = false;

    if (HAL_FDCAN_AddMessageToTxFifoQ(m_fdCAN, &m_txHeader, frame.data()) != HAL_OK)
    {
        m_txFifoReady = true;
        return false;
    }

    return true;
}

void CANProtocol::reply(CANProtocol::EMessageType type, CANProtocol::EResult result, uint32_t boardID)
{
    std::array<uint8_t, c_headerSize + sizeof(EResult)> data;

    writeUInt32(span{data}.subspan(sizeof(ECANMessageType)), boardID);

    data[0] = (uint8_t)ECANMessageType::eResponse;
    data[5] = (uint8_t)type;
    data[6] = (uint8_t)result;

    sendMessage(data);
}

/**
 * @brief   Initialize and start the CAN bus communication.
 *          Configures filters, notifications, and transmission delay compensation.
 * 
 * @return  bool
 *          true - CAN bus was configured correctly and started successfully.
 *          false - Configuration or start failed.
 */
bool CANProtocol::start()
{
    HAL_FDCAN_ConfigGlobalFilter(m_fdCAN,
                                 FDCAN_REJECT,
                                 FDCAN_REJECT,
                                 FDCAN_FILTER_REMOTE,
                                 FDCAN_FILTER_REMOTE);

    FDCAN_FilterTypeDef sFilter = {0};

    sFilter.IdType       = FDCAN_STANDARD_ID;
    sFilter.FilterIndex  = 0;
    sFilter.FilterType   = FDCAN_FILTER_RANGE;
    sFilter.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
    // Accept messages from board IDs 0x100 to 0x7FF (all valid CAN IDs)
    // This allows master (0x100) and all slaves to communicate
    sFilter.FilterID1    = 0x100;
    sFilter.FilterID2    = 0xFFFF;

    if (HAL_FDCAN_ConfigFilter(m_fdCAN, &sFilter) != HAL_OK)
        return false;

    HAL_FDCAN_ActivateNotification(m_fdCAN,
                                   FDCAN_IT_RX_FIFO0_NEW_MESSAGE |
                                   FDCAN_IT_BUS_OFF | FDCAN_IT_ERROR_PASSIVE | FDCAN_IT_ERROR_WARNING |
                                   FDCAN_IT_TX_COMPLETE | FDCAN_IT_TX_FIFO_EMPTY | FDCAN_IT_TX_ABORT_COMPLETE,
                                   0);

    if (HAL_FDCAN_ConfigTxDelayCompensation(m_fdCAN, m_fdCAN->Init.DataPrescaler * m_fdCAN->Init.DataTimeSeg1, 0) != HAL_OK)
        return false;

    if (HAL_FDCAN_EnableTxDelayCompensation(m_fdCAN) != HAL_OK)
        return false;

    return HAL_FDCAN_Start(m_fdCAN) == HAL_OK;
}

/**
 * @brief   Process incoming CAN messages from the message queue.
 *          Fetches new messages from hardware FIFO and processes queued messages.
 *          Messages addressed to this board or broadcast messages are processed.
 */
void CANProtocol::process()
{
    // Fetch new messages from CAN hardware first
    while (onMessageReceived())
    {
        // Keep fetching until FIFO is empty
    }
    
    while (!m_messages.empty())
    {
        const auto& msg = m_messages.front();
        cspan buf = msg.second;
        ECANMessageType type = static_cast<ECANMessageType>(buf[0]);
        uint32_t id = readUInt32(buf.subspan(sizeof(type)));

        // Process message if it's addressed to us (our board ID) or broadcast (0x0)
        if (id == m_txHeader.Identifier || id == 0)
        {
            buf = buf.subspan(sizeof(type) + sizeof(id));

            switch (type)
            {
            case ECANMessageType::eRequest:  processRequest(buf, msg.first); break;
            case ECANMessageType::eResponse: processResponse(buf, msg.first); break;
            }
        }
        // If message is not for us, discard it
        else
        {
            // Message not addressed to this board, skip it
        }

        m_messages.pop_front();
    }
}

void CANProtocol::setSlaveCallbacks(const std::function<void(uint32_t)>& pingCB,
                                    const std::function<bool(bool)>& displayCB,
                                    const std::function<void(int8_t, int8_t, uint8_t, uint16_t)>& setSegmentCB,
                                    const std::function<void(const uint8_t*, uint32_t, bool)>& waveFormCB,
                                    const std::function<bool(uint32_t)>& newBoardIDCB,
                                    const std::function<bool(uint8_t, uint8_t, uint8_t, uint16_t)>& drawPixelCB,
                                    const std::function<bool(bool)>& powerOnCB)
{
    m_pingCB = pingCB;
    m_displayCB = displayCB;
    m_setSegmentCB = setSegmentCB;
    m_waveFormCB = waveFormCB;
    m_newBoardIDCB = newBoardIDCB;
    m_drawPixelCB = drawPixelCB;
    m_powerOnCB = powerOnCB;
}

void CANProtocol::setMasterCallback(const std::function<void(uint32_t, CANProtocol::EMessageType, CANProtocol::EResult)>& commonCB)
{
    m_commonCB = commonCB;
}

/**
 * @brief   Send display command to local boards.
 *          Forces update to the screen on the target board(s).
 * 
 * @param   uint32_t boardID
 *          Board ID to send the command to. If 0x0 is provided, all local boards will accept the command.
 * @return  bool
 *          true - Command has been sent successfully.
 *          false - Failed to send the command.
 */
bool CANProtocol::display(uint32_t boardID)
{
    std::array<uint8_t, c_headerSize> request;

    writeUInt32(span{request}.subspan(sizeof(ECANMessageType)), boardID);

    request[0] = (uint8_t)ECANMessageType::eRequest;
    request[5] = (uint8_t)EMessageType::eDisplay;

    return sendMessage(request);
}

/**
 * @brief   Send segments data to local boards.
 *          Sends color and delay information for multiple segments. Data is automatically
 *          split into chunks if it exceeds the maximum message size.
 * 
 * @param   const std::vector<Segment>& segments
 *          Array of Segment objects containing hexagon, segment, color, and delay information.
 * @param   uint32_t boardID
 *          Board ID to send the data to. If 0x0 is provided, all local boards will accept the command.
 * @return  bool
 *          true - All segments data has been sent successfully.
 *          false - Failed to send one or more chunks.
 */
bool CANProtocol::sendSegmentsData(const std::vector<Segment>& segments, uint32_t boardID)
{
    constexpr const uint8_t c_maxSegmentsNum = (CAN_MESSAGE_LENGTH - c_headerSize - sizeof(uint8_t)) / sizeof(Segment);
    const uint8_t c_chunksNum = (segments.size() / c_maxSegmentsNum) + 1;

    std::span<const Segment> ptr(segments);
    std::vector<uint8_t> data;

    for (uint8_t i = 0; i < c_chunksNum; ++i)
    {
        uint8_t segsNum = std::min(c_maxSegmentsNum, (uint8_t)ptr.size());
        uint8_t length  = c_headerSize + sizeof(segsNum) + segsNum * sizeof(Segment);

        if (data.size() != length)
            data.resize(length);

        writeUInt32(span{data}.subspan(sizeof(ECANMessageType)), boardID);

        data[0] = (uint8_t)ECANMessageType::eRequest;
        data[5] = (uint8_t)EMessageType::eColorAndDelay;
        data[6] = segsNum;

        std::memcpy(data.data() + c_headerSize + sizeof(segsNum), ptr.data(), segsNum * sizeof(Segment));

        if (!sendMessage(data))
            return false;

        ptr = ptr.subspan(segsNum);

        HAL_Delay(5UL);
    }

    return true;
}

/**
 * @brief   Send waveform data to local boards.
 *          Waveform payload is automatically split into chunks if it exceeds the maximum message size.
 * 
 * @param   const cspan& waveform
 *          The waveform payload data. Will be split to chunks automatically.
 * @param   uint32_t boardID
 *          Board ID to send the waveform to. If 0x0 is provided, all local boards will accept the command.
 * @return  bool
 *          true - Waveform data has been sent successfully.
 *          false - Failed to send one or more chunks.
 */
bool CANProtocol::sendWaveform(const cspan& waveform, uint32_t boardID)
{
    cspan ptr(waveform);

    constexpr const int c_maxChunkLen = CAN_MESSAGE_LENGTH - c_headerSize - sizeof(bool) - sizeof(uint8_t);

    while (!ptr.empty())
    {
        const uint8_t chunkLen = std::min(c_maxChunkLen, (int)ptr.size());
        std::vector<uint8_t> data(c_headerSize + sizeof(bool) + sizeof(uint8_t) + chunkLen);

        writeUInt32(span{data}.subspan(sizeof(ECANMessageType)), boardID);

        data[0] = (uint8_t)ECANMessageType::eRequest;
        data[5] = (uint8_t)EMessageType::eWaveform;
        data[6] = chunkLen;
        data[7] = ptr.size() <= c_maxChunkLen;

        std::memcpy(data.data() + c_headerSize + sizeof(bool) + sizeof(uint8_t), ptr.data(), chunkLen);

        if (!sendMessage(data))
            return false;

        ptr = ptr.subspan(chunkLen);

        HAL_Delay(5UL);
    }

    return true;
}

bool CANProtocol::sendWaveformChunk(const cspan& waveform, uint16_t seq, uint8_t xferId, uint32_t boardID)
{
    const uint32_t offset = (uint32_t)seq * c_waveformAckedChunkLen;
    const uint8_t chunkLen = (uint8_t)std::min((uint32_t)c_waveformAckedChunkLen, (uint32_t)waveform.size() - offset);
    const bool isLast = (offset + chunkLen) >= waveform.size();

    std::array<uint8_t, CAN_MESSAGE_LENGTH> data;

    writeUInt32(span{data}.subspan(sizeof(ECANMessageType)), boardID);

    data[0] = (uint8_t)ECANMessageType::eRequest;
    data[5] = (uint8_t)EMessageType::eWaveformAcked;
    data[6] = xferId;
    data[7] = seq & 0xFF;
    data[8] = (seq >> 8) & 0xFF;
    data[9] = chunkLen;
    data[10] = isLast;

    std::memcpy(data.data() + c_headerSize + c_waveAckedHdr, waveform.data() + offset, chunkLen);

    return sendMessage(cspan(data.data(), c_headerSize + c_waveAckedHdr + chunkLen));
}

bool CANProtocol::sendWaveformAcked(const cspan& waveform, uint32_t boardID, uint8_t window,
                                    uint32_t ackTimeoutMs, uint32_t lastAckTimeoutMs,
                                    uint8_t maxRetries, WaveformTxStats* stats)
{
    WaveformTxStats local;
    WaveformTxStats& st = stats ? *stats : local;
    st = WaveformTxStats();

    if (waveform.empty() || boardID == 0 || window == 0)
        return false;

    const uint32_t total = (waveform.size() + c_waveformAckedChunkLen - 1) / c_waveformAckedChunkLen;
    if (total > 0xFFFF)
        return false;

    st.chunks = total;

    // New transfer ID, so the slave can tell a new transfer from a retransmission.
    const uint8_t xferId = ++m_waveTxId;

    uint32_t base = 0;     // Oldest chunk not ACKed yet.
    uint32_t next = 0;     // Next chunk to put on the bus.
    uint8_t  retries = 0;

    m_waveAckSeen = false;
    m_waveNackSeen = false;
    m_waveAckNext = 0;

    while (base < total)
    {
        // Fill the window.
        while (next < total && next < base + window)
        {
            if (!sendWaveformChunk(waveform, (uint16_t)next, xferId, boardID))
                return false;
            next++;
            st.framesSent++;
        }

        // Wait for progress. Longer timeout when the last chunk is out (slave burns flash + loads LUT).
        const uint32_t timeout = (next >= total) ? lastAckTimeoutMs : ackTimeoutMs;
        const uint32_t start = HAL_GetTick();
        bool progressed = false;

        while (!progressed)
        {
            process();

            if (m_waveNackSeen)
            {
                // Slave saw a gap: go back to the chunk it expects.
                m_waveNackSeen = false;
                st.nacks++;
                if (m_waveNackNext > base)
                    base = m_waveNackNext;
                next = base;
                progressed = true;
            }

            if (m_waveAckSeen)
            {
                m_waveAckSeen = false;
                if (m_waveAckNext > base)
                {
                    base = m_waveAckNext;
                    if (next < base)
                        next = base;
                    retries = 0;
                    progressed = true;
                }
            }

            if (!progressed && (HAL_GetTick() - start) >= timeout)
            {
                // Lost frame or lost ACK: resend everything not ACKed.
                st.timeouts++;
                if (++retries > maxRetries)
                {
                    st.retransmits = st.framesSent - st.chunks;
                    return false;
                }
                next = base;
                progressed = true;
            }
        }
    }

    st.retransmits = st.framesSent - st.chunks;
    return true;
}

bool CANProtocol::displayTimed(uint8_t color, uint32_t boardID, DisplayTiming& timing, uint32_t timeoutMs)
{
    if (boardID == 0)
        return false;

    std::array<uint8_t, c_headerSize + sizeof(color)> request;

    writeUInt32(span{request}.subspan(sizeof(ECANMessageType)), boardID);

    request[0] = (uint8_t)ECANMessageType::eRequest;
    request[5] = (uint8_t)EMessageType::eDisplayTimed;
    request[6] = color;

    m_displayTimedSeen = false;

    if (!sendMessage(request))
        return false;

    const uint32_t start = HAL_GetTick();
    while (!m_displayTimedSeen)
    {
        process();
        if (HAL_GetTick() - start >= timeoutMs)
            return false;
    }

    timing = m_displayTiming;
    return m_displayTimedResult == EResult::eSuccess;
}

void CANProtocol::setDisplayTimedCallback(const std::function<bool(uint8_t, DisplayTiming&)>& cb)
{
    m_displayTimedCB = cb;
}

void CANProtocol::processWaveformAcked(const cspan& msg, uint32_t sender)
{
    // msg: [type][xferId][seqLo][seqHi][len][isLast][data...]
    const uint8_t  xferId  = msg[1];
    const uint16_t seq     = msg[2] | (msg[3] << 8);
    const uint8_t  len     = msg[4];
    const bool     isLast  = msg[5] != 0;

    if (len > c_waveformAckedChunkLen)
        return;

    // Start over on a new transfer ID, or on chunk 0 once the previous transfer finished
    // (a rebooted master starts its IDs again). Other chunks of a finished transfer are
    // duplicates whose ACK was lost and are only re-ACKed below.
    if (xferId != m_waveRxId || (seq == 0 && !m_waveRxActive))
    {
        m_waveRxActive = true;
        m_waveRxId = xferId;
        m_waveRxNext = 0;
    }

    bool inOrder = true;

    if (m_waveRxActive && seq == m_waveRxNext)
    {
        m_waveFormCB(msg.data() + 1 + c_waveAckedHdr, len, isLast);
        m_waveRxNext++;
        if (isLast)
            m_waveRxActive = false;
    }
    else if (m_waveRxActive && seq > m_waveRxNext)
    {
        // Gap: a frame was lost. Ask for the expected one.
        inOrder = false;
    }
    // seq < next: duplicate (our ACK was lost). Do not apply again, just ACK.

    // Reply: [type][result][xferId][nextLo][nextHi]
    std::array<uint8_t, c_headerSize + sizeof(EResult) + sizeof(uint8_t) + sizeof(uint16_t)> data;

    writeUInt32(span{data}.subspan(sizeof(ECANMessageType)), sender);

    data[0] = (uint8_t)ECANMessageType::eResponse;
    data[5] = (uint8_t)EMessageType::eWaveformAcked;
    data[6] = (uint8_t)(inOrder ? EResult::eSuccess : EResult::eFailure);
    data[7] = xferId;
    data[8] = m_waveRxNext & 0xFF;
    data[9] = (m_waveRxNext >> 8) & 0xFF;

    sendMessage(data);
}

/**
 * @brief   Send new board ID to a local board.
 * 
 * @param   int16_t oldID
 *          Current board ID that should be updated. Can't be 0.
 * @param   int16_t newID
 *          New board ID that will be set instead of the old one. Can't be 0.
 * @return  bool
 *          true - Command has been sent successfully.
 *          false - Invalid IDs (0) or failed to send the command.
 */
bool CANProtocol::sendNewBoardID(int16_t oldID, int16_t newID)
{
    if (oldID != 0 && newID != 0)
    {
        std::array<uint8_t, c_headerSize + sizeof(newID)> request;

        writeUInt32(span{request}.subspan(sizeof(ECANMessageType)), oldID);

        request[0] = (uint8_t)ECANMessageType::eRequest;
        request[5] = (uint8_t)EMessageType::eSetBoardID;

        writeInt16(span{request}.subspan(c_headerSize), newID);

        return sendMessage(request);
    }

    return false;
}

/**
 * @brief   Send drawPixel command to local boards.
 *          Draws a single pixel at specified coordinates with color and delay.
 * 
 * @param   uint8_t x
 *          X coordinate of the pixel.
 * @param   uint8_t y
 *          Y coordinate of the pixel.
 * @param   uint8_t color
 *          Color value for the pixel.
 * @param   uint16_t delay
 *          Pipeline delay for the pixel.
 * @param   uint32_t boardID
 *          Board ID to send the command to. If 0x0 is provided, all local boards will accept the command.
 * @return  bool
 *          true - Command has been sent successfully.
 *          false - Failed to send the command.
 */
bool CANProtocol::sendDrawPixel(uint8_t x, uint8_t y, uint8_t color, uint16_t delay, uint32_t boardID)
{
    std::array<uint8_t, c_headerSize + sizeof(x) + sizeof(y) + sizeof(color) + sizeof(delay)> request;

    writeUInt32(span{request}.subspan(sizeof(ECANMessageType)), boardID);

    request[0] = (uint8_t)ECANMessageType::eRequest;
    request[5] = (uint8_t)EMessageType::eDrawPixel;
    request[6] = x;
    request[7] = y;
    request[8] = color;
    
    // Write delay as two bytes (little-endian)
    request[9] = delay & 0xFF;
    request[10] = (delay >> 8) & 0xFF;

    return sendMessage(request);
}

bool CANProtocol::sendPowerOn(uint32_t boardID, bool keepPower)
{
    std::array<uint8_t, c_headerSize + sizeof(bool)> request;

    writeUInt32(span{request}.subspan(sizeof(ECANMessageType)), boardID);

    request[0] = (uint8_t)ECANMessageType::eRequest;
    request[5] = (uint8_t)EMessageType::ePowerOn;
    request[6] = keepPower ? 1 : 0;

    return sendMessage(request);
}

/**
 * @brief   Send powerOn command to multiple boards and wait for all to complete.
 *          This is a blocking function that waits for all boards to respond with a ping.
 * 
 * @param   const std::vector<uint32_t>& boardIDs
 *          Array of board IDs to send powerOn command to.
 * @param   bool keepPower
 *          Keep power parameter (similar to display function).
 * @param   uint32_t timeoutMs
 *          Maximum time to wait for all boards to respond (in milliseconds). Default is 10000ms.
 * @return  bool
 *          true - All boards successfully powered on and responded.
 *          false - Timeout occurred or one or more boards failed to respond.
 */
bool CANProtocol::synchronizedPowerOn(const std::vector<uint32_t>& boardIDs, bool keepPower, uint32_t timeoutMs)
{
    if (boardIDs.empty())
        return true;

    // Clear previous state
    m_waitingPowerOnBoards.clear();
    m_powerOnSyncActive = true;

    // Send powerOn command to all boards
    for (uint32_t boardID : boardIDs)
    {
        if (boardID != 0 && boardID != 0x100) // Don't send to master board
        {
            if (!sendPowerOn(boardID, keepPower))
            {
                m_powerOnSyncActive = false;
                return false;
            }
            m_waitingPowerOnBoards.insert(boardID);
        }
    }

    // Wait for all boards to respond with pings
    uint32_t startTime = HAL_GetTick();
    while (!m_waitingPowerOnBoards.empty())
    {
        // Fetch new messages from CAN hardware
        onMessageReceived();
        
        // Process incoming messages
        process();

        // Check timeout
        if (HAL_GetTick() - startTime > timeoutMs)
        {
            m_powerOnSyncActive = false;
            m_waitingPowerOnBoards.clear();
            return false;
        }

        // Small delay to prevent busy waiting
        HAL_Delay(1);
    }

    m_powerOnSyncActive = false;
    return true;
}

/**
 * @brief   Send PING/PONG packet to boards.
 * 
 * @param   uint32_t boardID
 *          Board ID to send the packet to. If 0x0 is provided, all local boards will accept the command.
 *          If it's 0x1, the main board will receive the packet.
 * @param   ECANMessageType type
 *          Indicates whether it's PING or PONG packet. eRequest means it's a PING packet, eResponse - PONG.
 *          Default is eRequest (PING).
 * @return  bool
 *          true - Command has been sent successfully.
 *          false - Failed to send the command.
 */
bool CANProtocol::ping(uint32_t boardID, ECANMessageType type)
{
    std::array<uint8_t, c_headerSize> request;

    writeUInt32(span{request}.subspan(sizeof(ECANMessageType)), boardID);

    request[0] = (uint8_t)type;
    request[5] = (uint8_t)EMessageType::ePing;

    return sendMessage(request);
}

void CANProtocol::parseSegmentsData(const cspan& segments)
{
    const uint8_t c_num = segments[0];
    cspan ptr(segments.subspan(sizeof(c_num)));

    for (uint8_t i = 0; i < c_num; ++i)
    {
        Segment seg;

        std::memcpy(&seg, ptr.data(), sizeof(Segment));

        m_setSegmentCB(seg.hexagon, seg.segment, seg.color, seg.delay);

        ptr = ptr.subspan(sizeof(seg));
    }
}

void CANProtocol::processRequest(const cspan& msg, uint32_t sender)
{
    EMessageType type = static_cast<EMessageType>(msg[0]);

    switch (type)
    {
    case EMessageType::eColorAndDelay:
        {
            parseSegmentsData(msg.subspan(sizeof(type)));
            reply(type, EResult::eSuccess, sender);
            break;
        }

    case EMessageType::eWaveform:
        {
            m_waveFormCB(msg.data() + sizeof(EMessageType) + sizeof(bool) + sizeof(uint8_t),
                         (int)msg[1],
                         (bool)msg[2]);

            if ((bool)msg[2])
                reply(type, EResult::eSuccess, sender);

            break;
        }

    case EMessageType::eDisplay:
        {
            reply(type, m_displayCB(false) ? EResult::eSuccess : EResult::eFailure, sender);
            break;
        }

    case EMessageType::eSetBoardID:
        {
            int16_t newID = *(int16_t*)msg.subspan(sizeof(type)).data();

            if (newID != 0 && m_newBoardIDCB(newID))
            {
                m_txHeader.Identifier = newID;
                reply(type, EResult::eSuccess, sender);
            }
            else
            {
                reply(type, EResult::eFailure, sender);
            }

            break;
        }

    case EMessageType::ePing:
        {
            // Check if this ping is part of powerOn synchronization
            if (m_powerOnSyncActive && m_waitingPowerOnBoards.find(sender) != m_waitingPowerOnBoards.end())
            {
                // Remove from waiting list
                m_waitingPowerOnBoards.erase(sender);
            }
            
            ping(sender, ECANMessageType::eResponse);
            m_pingCB(sender);
            break;
        }

    case EMessageType::eDrawPixel:
        {
            if (msg.size() >= sizeof(EMessageType) + sizeof(uint8_t) + sizeof(uint8_t) + sizeof(uint8_t) + sizeof(uint16_t))
            {
                uint8_t x = msg[1];
                uint8_t y = msg[2];
                uint8_t color = msg[3];
                uint16_t delay = msg[4] | (msg[5] << 8);
                
                bool success = m_drawPixelCB(x, y, color, delay);
                reply(type, success ? EResult::eSuccess : EResult::eFailure, sender);
            }
            else
            {
                reply(type, EResult::eFailure, sender);
            }
            break;
        }

    case EMessageType::eWaveformAcked:
        {
            processWaveformAcked(msg, sender);
            break;
        }

    case EMessageType::eDisplayTimed:
        {
            // Runs the whole refresh (seconds) before replying. Reply: [type][result][DisplayTiming].
            DisplayTiming timing;
            const bool ok = m_displayTimedCB(msg[1], timing);

            std::array<uint8_t, c_headerSize + sizeof(EResult) + sizeof(DisplayTiming)> data;

            writeUInt32(span{data}.subspan(sizeof(ECANMessageType)), sender);

            data[0] = (uint8_t)ECANMessageType::eResponse;
            data[5] = (uint8_t)type;
            data[6] = (uint8_t)(ok ? EResult::eSuccess : EResult::eFailure);
            std::memcpy(data.data() + c_headerSize + sizeof(EResult), &timing, sizeof(timing));

            sendMessage(data);
            break;
        }

    case EMessageType::ePowerOn:
        {
            bool keepPower = msg.size() > sizeof(EMessageType) && msg[1] != 0;
            bool success = m_powerOnCB(keepPower);
            
            if (success)
            {
                // Send ping to master board (0x0 = broadcast, master will receive it)
                // The master will identify us by the CAN frame identifier (sender)
                ping(0x0, ECANMessageType::eRequest);
            }
            
            reply(type, success ? EResult::eSuccess : EResult::eFailure, sender);
            break;
        }
    }
}

void CANProtocol::processResponse(const cspan& msg, uint32_t sender)
{
    if (msg.size() < 2)
        return; // Invalid message size
    
    EMessageType type = static_cast<EMessageType>(msg[0]);
    EResult result = static_cast<EResult>(msg[1]);

    switch (type)
    {
    case EMessageType::eWaveformAcked:
        {
            // [type][result][xferId][nextLo][nextHi]. Ignore ACKs of older transfers.
            if (msg.size() < 5 || msg[2] != m_waveTxId)
                break;

            const uint16_t nextExpected = msg[3] | (msg[4] << 8);

            if (result == EResult::eSuccess)
            {
                if (!m_waveAckSeen || nextExpected > m_waveAckNext)
                    m_waveAckNext = nextExpected;
                m_waveAckSeen = true;
            }
            else
            {
                m_waveNackNext = nextExpected;
                m_waveNackSeen = true;
            }
            break;
        }

    case EMessageType::eDisplayTimed:
        {
            if (msg.size() < sizeof(EMessageType) + sizeof(EResult) + sizeof(DisplayTiming))
                break;

            std::memcpy(&m_displayTiming, msg.data() + sizeof(EMessageType) + sizeof(EResult), sizeof(DisplayTiming));
            m_displayTimedResult = result;
            m_displayTimedSeen = true;
            break;
        }

    case EMessageType::eColorAndDelay:
    case EMessageType::eWaveform:
    case EMessageType::eDisplay:
    case EMessageType::ePing:
    case EMessageType::eSetBoardID:
    case EMessageType::eDrawPixel:
    case EMessageType::ePowerOn:
        if (m_commonCB)
        {
            m_commonCB(sender, type, result);
        }
        break;
    }
}

/**
 * @brief   Universal incoming data callback that should be triggered every time a new message comes via CAN bus.
 *          Fetches a message from the hardware FIFO and adds it to the message queue.
 * 
 * @return  bool
 *          true - Message has been taken from the queue successfully.
 *          false - No message available in the FIFO.
 */
bool CANProtocol::onMessageReceived()
{
    FDCAN_RxHeaderTypeDef rxh;

    // Frames can now be shorter than 64 bytes; clear so no bytes of the previous frame remain.
    m_buffer.fill(0);

    HAL_StatusTypeDef res = HAL_FDCAN_GetRxMessage(m_fdCAN, FDCAN_RX_FIFO0, &rxh, m_buffer.data());

    if (res == HAL_OK)
    {
        m_messages.push_back({rxh.Identifier, m_buffer});
        return true;
    }

    return false;
}

/**
 * @brief   Sets the FIFO flag to true to indicate that a new message can be sent now.
 *          This should be called from the CAN transmission complete interrupt handler.
 */
void CANProtocol::onTransmissionDone()
{
    m_txFifoReady = true;
}

/**
 * @brief   Set the board identifier for this CAN node.
 * 
 * @param   uint32_t id
 *          Board ID to set. Should be within 0x0001 - 0x07FF range (0x0001 is used for the main board).
 */
void CANProtocol::setBoardID(uint32_t id)
{
    m_txHeader.Identifier = id;
}

/**
 * @brief   Get the current board identifier.
 * 
 * @return  uint32_t
 *          Current board ID.
 */
uint32_t CANProtocol::getBoardID() const
{
    return m_txHeader.Identifier;
}
