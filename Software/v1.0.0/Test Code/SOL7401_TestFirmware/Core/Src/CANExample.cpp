/*
 * CANExample.cpp
 *
 *  Created on: Jan 29, 2026
 *      Author: Soldered-25
 */
#include "examples.h"
#include <cstdio>

extern TIM_HandleTypeDef htim15;

CANProtocol* can = nullptr;

bool MasterSlave;

bool pingedBack = false;

/**
 * @brief Callback function called when a ping packet is received
 * 
 * This function is called by the CAN protocol library when a ping packet
 * is received from another board. It provides visual feedback by toggling
 * the debug LED to indicate successful communication.
 * 
 * @param _boardId ID of the board that sent the ping (unused)
 */
void pingPacketLedAck(uint32_t /*_boardId*/)
{
    pingedBack = true;
}

/**
 * @brief Callback function called when master receives a response from a slave
 * 
 * This function is called when the master board receives a response message
 * from a slave board. It prints information about the response for debugging.
 * 
 * @param senderId ID of the board that sent the response
 * @param type Type of message that was responded to
 * @param result Result of the operation (success or failure)
 */
void onMasterResponse(uint32_t senderId, CANProtocol::EMessageType type, CANProtocol::EResult result)
{
    // Print response information for debugging
    printf("CAN response from board 0x%04lx, message type=%u, result=%u\r\n",
           senderId,
           static_cast<unsigned>(type),
           static_cast<unsigned>(result));
}

/**
 * @brief Callback function to set a new board ID in flash memory
 * 
 * This function writes a new board ID to flash memory. The board ID is stored
 * in a specific flash sector and persists across power cycles. This allows
 * boards to have unique identifiers on the CAN network.
 * 
 * @param id New board ID to write (must be in range 0x0001-0x07FF)
 * @return true if the ID was successfully written, false otherwise
 */
bool onSetNewBoardID(uint32_t id)
{
    bool result = false;

    // Unlock flash memory for writing
    // Flash memory is write-protected by default for safety
    HAL_FLASH_Unlock();

    // Disable interrupts during flash operations
    // Flash operations are timing-critical and must not be interrupted
    __disable_irq();

    // Configure flash erase operation
    FLASH_EraseInitTypeDef erase;
    uint32_t err = 0;

    // Set erase parameters
    erase.TypeErase = FLASH_TYPEERASE_SECTORS;  // Erase by sectors
    erase.Banks = FLASH_BANK_1;                 // Use flash bank 1
    erase.Sector = (FLASH_ID_START - FLASH_BASE) / FLASH_SECTOR_SIZE;  // Calculate sector number
    erase.NbSectors = 1;                        // Erase one sector

    // Erase the flash sector
    HAL_FLASHEx_Erase(&erase, &err);

    // Check if erase was successful (0xFFFFFFFF means success)
    if (err == 0xFFFFFFFF)
    {
        // Prepare data to write (quadword = 128 bits = 4 x 32-bit words)
        // First word is the board ID, others are filled with 0xFFFFFFFF
        uint32_t quadword[4] = {id, 0xFFFFFFFFU, 0xFFFFFFFFU, 0xFFFFFFFFU};
        
        // Program the flash memory with the new board ID
        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_QUADWORD, FLASH_ID_START, (uint32_t)quadword) == HAL_OK)
        {
            printf("New board ID has been set to 0x%04lx\r\n", id);

            // Update the CAN protocol with the new board ID
            if (can != nullptr)
                can->setBoardID(id);

            result = true;
        }
    }

    // Lock flash memory to prevent accidental writes
    HAL_FLASH_Lock();

    // Re-enable interrupts
    __enable_irq();

    return result;
}

/**
 * @brief Read board ID from flash memory or assign default if not found
 * 
 * This function reads the board ID from flash memory. If no valid ID is found
 * (flash contains 0xFFFFFFFF), it writes the default board ID. The board ID
 * is used to uniquely identify this board on the CAN network.
 */
void readBoardID()
{
    // Read board ID from flash memory
    // FLASH_ID_START is the address where the board ID is stored
    const uint32_t* boardID = (const uint32_t*)FLASH_ID_START;

    // Check if flash contains a valid board ID
    // 0xFFFFFFFF means the flash sector is erased (no ID written yet)
    if (*boardID == 0xffffffff)
    {
        // No board ID found, write the default one
        printf("Board ID not found in flash, writing default ID 0x%04x\r\n", BOARD_ID);
        onSetNewBoardID(BOARD_ID);
    }
    else
    {
        // Valid board ID found, use it
        printf("Board ID read from flash: 0x%04lx\r\n", *boardID);
        
        // Set the CAN protocol with the board ID
        if (can != nullptr)
            can->setBoardID(*boardID);
    }
}


/**
 * @brief Configure the board to operate in slave mode
 * 
 * In slave mode, the board receives commands from a master board via CAN bus
 * and executes them. This includes initializing the IST7400 display driver
 * and setting up callbacks for various CAN commands like display updates,
 * pixel drawing, waveform loading, etc.
 */
void setBoardToSlaveMode()
{
	printf("Configuring board for slave mode...\n");
	
	// Configure all GPIO pins used for driving the IST7400 TCON display driver
	// These pins control communication and control signals for the display
	
	// SCL (Serial Clock) pin - used for SPI-like communication
	ist.configSCLPin(IST7401_SPI_SCK_NT_GPIO_Port, IST7401_SPI_SCK_NT_Pin);
	
	// SDA (Serial Data) pin - used for data transmission
	ist.configSDAPin(IST7401_SPI_DATA_NT_GPIO_Port, IST7401_SPI_DATA_NT_Pin);
	
	// LE (Latch Enable) pin - latches data into the driver
	ist.configLEPin(IST7401_LE_GPIO_Port, IST7401_LE_Pin);
	
	// COM (Common) pin - common electrode control
	ist.configCOMPin(IST7401_COMMON_GPIO_Port, IST7401_COMMON_Pin);
	
	// A0 pin - address/control line
	ist.configA0Pin(IST7401_A0_GPIO_Port, IST7401_A0_Pin);
	
	// Power enable pin - controls power to the IST7401 driver
	ist.configPWRPin(POWER_EN_IST7401_GPIO_Port, POWER_EN_IST7401_Pin, false);
	
	// Reset pin - hardware reset for the driver
	ist.configRstPin(IST7401_RESET_GPIO_Port, IST7401_RESET_Pin);
	
	// Configure Chip Select (CS) pins for multiple IST7401 drivers (0-3)
	ist.configCSPin(0, IST7401_SPI_CS1_GPIO_Port, IST7401_SPI_CS1_Pin);
	ist.configCSPin(1, IST7401_SPI_CS2_GPIO_Port, IST7401_SPI_CS2_Pin);
	ist.configCSPin(2, IST7401_SPI_CS3_GPIO_Port, IST7401_SPI_CS3_Pin);
	ist.configCSPin(3, IST7401_SPI_CS4_GPIO_Port, IST7401_SPI_CS4_Pin);
	
	// Busy pin - indicates when the driver is busy processing commands
	ist.configBusyNPin(IST7401_BUSY_GPIO_Port, IST7401_BUSY_Pin);

	printf("Initializing IST7400 display driver...\n");
	
	// Initialize the IST7400 library
	// Parameter 4 specifies the number of parallel driver lines
	// htim15 is used for timing-critical delays
	if (!ist.init(4, &htim15))
	{
		printf("ERROR: IST7400 Library initialization failed!\n");
		Error_Handler();
	}

	printf("Configuring pin mapping...\n");
	
	// Configure the pin mapping which defines how display segments map to driver outputs
	// pinMappingDefine contains the mapping configuration (defined in pinMapping.h)
	if (!ist.configPinMaping(pinMappingDefine, 1))
	{
		printf("ERROR: Pin mapping configuration failed!\n");
		Error_Handler();
	}

	printf("Setting up CAN slave callbacks...\n");
	
	// Set up callbacks for various CAN commands that the slave will handle
	// These callbacks are called when the master sends commands to this slave board
	can->setSlaveCallbacks(
		pingPacketLedAck,  // Callback for ping packets (LED feedback)
		std::bind(&IST7400::display, &ist, std::placeholders::_1),  // Display update command
		std::bind(&IST7400::setSegmentColor, &ist, std::placeholders::_1, std::placeholders::_2, 
		          std::placeholders::_3, std::placeholders::_4),  // Set segment color command
		std::bind(&IST7400::setWaveformChunkedDefault, &ist, std::placeholders::_1, 
		          std::placeholders::_2, std::placeholders::_3),  // Load waveform data command
		onSetNewBoardID,  // Set new board ID command
		std::bind(&IST7400::drawPixel, &ist, std::placeholders::_1, std::placeholders::_2, 
		          std::placeholders::_3, std::placeholders::_4),  // Draw pixel command
		[](bool){ return IST7400::getInstance()->powerOn(); }  // Power on command
	);
}

/**
 * @brief Configure the board to operate in master mode
 * 
 * In master mode, the board sends commands to slave boards via CAN bus.
 * This function sets up the callback that receives responses from slaves.
 */
void setBoardToMasterMode()
{
	printf("Configuring board for master mode...\n");
	
	if (can != nullptr)
	{
		// Set callback to receive responses from slave boards
		can->setMasterCallback(onMasterResponse);
	}
}

/**
 * @brief Example demonstrating CAN bus communication protocol
 * 
 * This example demonstrates the CAN bus communication system for the SOL7401 board.
 * The board can operate in two modes:
 * - Master mode: Sends commands to slave boards
 * - Slave mode: Receives and processes commands from master board
 * 
 * The example initializes the CAN protocol, reads/assigns a board ID from flash,
 * and demonstrates communication between boards. In master mode, it sends a test
 * pixel drawing command. In slave mode, it continuously processes incoming CAN messages.
 * 
 * @param hfdcan2 Pointer to FDCAN2 handle for CAN bus communication
 * @param _htim15 Pointer to TIM15 handle (unused, accessed directly from main.cpp)
 */
void runCANExample(FDCAN_HandleTypeDef* hfdcan2, TIM_HandleTypeDef* _htim15)
{
	printf("\n=== Running CAN Bus Communication TEST ===\n");
	
	(void)_htim15; // htim15 is now accessed directly from main.cpp
	
	// Enable power to the CAN bus transceiver
	HAL_GPIO_WritePin(POWER_EN_CAN_GPIO_Port, POWER_EN_CAN_Pin, GPIO_PIN_SET);
	
	// Create CAN protocol instance
	// Using static to ensure it persists for the lifetime of the program
	// This is necessary because interrupt callbacks need access to this instance
	static CANProtocol canInstance(hfdcan2);
	can = &canInstance;
	
	printf("Checking board mode (Master/Slave)...\n");
	// Switch is LOW - configure as Slave board
	setBoardToSlaveMode();
	MasterSlave = 1;  // 1 = Slave mode
	printf("Board configured as SLAVE mode.\n");

	printf("Initializing CAN bus communication...\n");
	
	// Read board ID from flash memory or assign default if not found
	// The board ID uniquely identifies this board on the CAN network
	can->setBoardID(0x200);

	printf("Board ID: 0x%04lx\n", can->getBoardID());
	
	// Start the CAN bus communication library
	// This configures filters, notifications, and transmission delay compensation
	if (!can->start())
	{
		printf("ERROR: CAN Bus library initialization failed!\n");
		printf("Check CAN bus connections and termination.\n");
		printf("CAN: FAIL\n");
		// Enter infinite loop on failure
		while(1)
		{
			HAL_Delay(1000);
		}
	}

	printf("CAN bus communication started successfully.\n");
	printf("CAN: OK\n");

	printf("Waiting for commands from master board...\n");
	printf("(Press reset to exit)\n");

	// Continuously process incoming CAN messages
	// This loop handles all incoming commands from the master board
	while(!pingedBack)
	{
		// Process queued messages and fetch new ones from hardware FIFO
		can->process();
	}
	//getchar();



	// Wait for 'A' character via UART to confirm test
	printf("Now, connect the described jumpers to the loopback port and disconnect the 5-pin CAN cable from the INPUT / OUTPUT port to the LOOPBACK port and press Yes: ");
	char response = 0;
	getchar();
	if (scanf("%c", &response) == 1)
	{
		if (response == 'A' || response == 'a')
		{
			printf("CAN test confirmed.\n");
		}
		else
		{
			printf("CAN: FAIL\n");
			// Enter infinite loop on failure
			while(1)
			{
				HAL_Delay(1000);
			}
		}
	}
	else
	{
		printf("CAN: FAIL\n");
		// Enter infinite loop on failure
		while(1)
		{
			HAL_Delay(1000);
		}
	}
	can->process();
	can->process();
	can->process();
	// Second while loop - continue processing CAN messages
	printf("Continuing CAN message processing...\n");
	pingedBack=false;
	while(!pingedBack)
	{
		// Process queued messages and fetch new ones from hardware FIFO
		can->process();
	}
	
	printf("=== CAN Test Completed ===\n\n");
}
