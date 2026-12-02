#ifndef CAN_H
#define CAN_H
#include "stm32h5xx_hal.h"

#include <algorithm>
#include <array>
#include <deque>
#include <functional>
#include <vector>
#include <set>
#include "span.h"

#define CAN_MESSAGE_LENGTH 64

using cspan = std::span<const uint8_t>;
using span  = std::span<uint8_t>;
/**
 * @brief The CANProtocol class - a CAN bus master/slave protocol implementation. Can be used on both local and main boards
 */
class CANProtocol
{
public:
    enum class EResult : uint8_t
    {
        eSuccess = 1,
        eFailure
    };

    /**
     * @brief The EMessageType enum - actions that can be performed by local boards
     */
    enum class EMessageType : uint8_t
    {
        eColorAndDelay = 1,
        eWaveform,
        ePing,
        eDisplay,
        eSetBoardID,
        eDrawPixel,
        ePowerOn
    };

    /**
     * @brief The ECANMessageType enum - indicates whether the message is request or response
     *         within CAN bus communication
     */
    enum class ECANMessageType : uint8_t
    {
        eRequest = 1,
        eResponse
    };

    /**
     * @brief The Segment class
     *
     *        A packed segment information that used on the main board to send segments colors and delays to local boards.
     *        Indices are counted starting from 0 (0 is the first hexagon/segment).
     */
    struct __attribute__((packed)) Segment
    {
        int8_t   hexagon = -1;
        int8_t   segment = -1;
        uint8_t  color   = 0;
        uint16_t delay   = 0;
    };

public:
    /**
     * @brief   Constructor for CANProtocol class.
     * 
     * @param   FDCAN_HandleTypeDef* can
     *          Pointer to FDCAN handler.
     */
    explicit CANProtocol(FDCAN_HandleTypeDef* can);

    /**
     * @brief   Initialize and start the CAN bus communication.
     *          Configures filters, notifications, and transmission delay compensation.
     * 
     * @return  bool
     *          true - CAN bus was configured correctly and started successfully.
     *          false - Configuration or start failed.
     */
    bool start();

    /**
     * @brief   Process incoming CAN messages from the message queue.
     *          Fetches new messages from hardware FIFO and processes queued messages.
     *          Messages addressed to this board or broadcast messages are processed.
     */
    void process();

    /**
     * @brief   Set callbacks for processing commands on local boards.
     *          This method is used to define callbacks on local boards to process commands.
     * 
     * @param   const std::function<void(uint32_t)>& pingCB
     *          Callback that's being called when PING packet is accepted. PONG packet is sent back automatically.
     *          The parameter is the sender board ID.
     * @param   const std::function<bool(bool)>& displayCB
     *          Callback that's being called when the display command is triggered.
     *          It should return true when the display procedure is finished.
     * @param   const std::function<void(int8_t, int8_t, uint8_t, uint16_t)>& setSegmentCB
     *          Callback for segment data. Can be called multiple times depending on number of segments received via CAN.
     * @param   const std::function<void(const uint8_t*, uint32_t, bool)>& waveFormCB
     *          Callback for waveform data to store on flash memory. Comes as set of chunks, usually called multiple times.
     * @param   const std::function<bool(uint32_t)>& newBoardIDCB
     *          Callback for setting a new ID for the local board.
     * @param   const std::function<bool(uint8_t, uint8_t, uint8_t, uint16_t)>& drawPixelCB
     *          Callback for drawing a pixel at specified coordinates with color and delay.
     * @param   const std::function<bool(bool)>& powerOnCB
     *          Callback for powering on the display. Should return true on success.
     *          After powering on, the board should send a ping to master (0x100).
     */
    void setSlaveCallbacks(const std::function<void(uint32_t)>& pingCB,
                           const std::function<bool(bool)>& displayCB,
                           const std::function<void(int8_t, int8_t, uint8_t, uint16_t)>& setSegmentCB,
                           const std::function<void(const uint8_t*, uint32_t, bool)>& waveFormCB,
                           const std::function<bool(uint32_t)>& newBoardIDCB,
                           const std::function<bool(uint8_t, uint8_t, uint8_t, uint16_t)>& drawPixelCB,
                           const std::function<bool(bool)>& powerOnCB);

    /**
     * @brief   Set the callback on main board to receive local boards responses.
     * 
     * @param   const std::function<void(uint32_t, EMessageType, EResult)>& commonCB
     *          Callback function that receives board ID, message type, and result.
     */
    void setMasterCallback(const std::function<void(uint32_t, EMessageType, EResult)>& commonCB);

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
    bool display(uint32_t boardID);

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
    bool sendSegmentsData(const std::vector<Segment>& segments, uint32_t boardID);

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
    bool sendWaveform(const cspan& waveform, uint32_t boardID);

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
    bool sendNewBoardID(int16_t oldID, int16_t newID);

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
    bool sendDrawPixel(uint8_t x, uint8_t y, uint8_t color, uint16_t delay, uint32_t boardID);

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
    bool synchronizedPowerOn(const std::vector<uint32_t>& boardIDs, bool keepPower, uint32_t timeoutMs = 10000);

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
    bool ping(uint32_t boardID, ECANMessageType type = ECANMessageType::eRequest);

    /**
     * @brief   Universal incoming data callback that should be triggered every time a new message comes via CAN bus.
     *          Fetches a message from the hardware FIFO and adds it to the message queue.
     * 
     * @return  bool
     *          true - Message has been taken from the queue successfully.
     *          false - No message available in the FIFO.
     */
    bool onMessageReceived();

    /**
     * @brief   Sets the FIFO flag to true to indicate that a new message can be sent now.
     *          This should be called from the CAN transmission complete interrupt handler.
     */
    void onTransmissionDone();

    /**
     * @brief   Set the board identifier for this CAN node.
     * 
     * @param   uint32_t id
     *          Board ID to set. Should be within 0x0001 - 0x07FF range (0x0001 is used for the main board).
     */
    void setBoardID(uint32_t id);

    /**
     * @brief   Get the current board identifier.
     * 
     * @return  uint32_t
     *          Current board ID.
     */
    uint32_t getBoardID() const;

private:
    void parseSegmentsData(const cspan& segments);
    void processRequest(const cspan& msg, uint32_t sender);
    void processResponse(const cspan& msg, uint32_t sender);
    bool sendMessage(const cspan& msg);
    void reply(EMessageType type, EResult result, uint32_t boardID);
    bool sendPowerOn(uint32_t boardID, bool keepPower);

    using Buffer = std::array<uint8_t, CAN_MESSAGE_LENGTH>;
    using Message = std::pair<uint32_t, Buffer>;

private:
    FDCAN_HandleTypeDef* m_fdCAN;
    Buffer               m_buffer;
    std::deque<Message>  m_messages;
    int8_t               m_chunksNum;
    bool                 m_txFifoReady;
    FDCAN_TxHeaderTypeDef m_txHeader;
    std::function<void(uint32_t)>                          m_pingCB;
    std::function<bool(bool)>                              m_displayCB;
    std::function<void(int8_t, int8_t, uint8_t, uint16_t)> m_setSegmentCB;
    std::function<void(const uint8_t*, uint32_t, bool)>    m_waveFormCB;
    std::function<void(uint32_t, EMessageType, EResult)>   m_commonCB;
    std::function<bool(uint32_t)>                          m_newBoardIDCB;
    std::function<bool(uint8_t, uint8_t, uint8_t, uint16_t)> m_drawPixelCB;
    std::function<bool(bool)>                              m_powerOnCB;
    
    // Synchronization state for synchronizedPowerOn
    std::set<uint32_t>                                     m_waitingPowerOnBoards;
    bool                                                   m_powerOnSyncActive;
};

#endif
