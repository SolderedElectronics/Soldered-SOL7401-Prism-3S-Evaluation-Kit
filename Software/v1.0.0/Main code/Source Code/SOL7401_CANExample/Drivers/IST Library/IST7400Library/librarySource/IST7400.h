
/**
* ----------------------------------------------------------------------------
* @file IST7400.h
* @brief SWTCON for IST7400LB1
*           Gen : 1
*           MCU : Not Limited
*           Chip : IST7400LB1 
*           Interface : 4-line SPI interface
*           WF LUT TABLE SIZE : X
*               X : malloc RAM, return 0 when failed
*               A : 4k bytes, 4*1024 = 6*682 = 16*256
*               B : 9k bytes, 9*1024 = 6*1536 = 16*576
*               C : 12k bytes, 12*1024 = 6*2048 = 16*768
*               D : 32k bytes, 32*1024 = 6*5461 = 16*2048
* ---------------------------------------------------------------------------
* @author Simon Huang (simon.huang@eink.com)
* @date 2025-04-22 SWTCON V2.0
* 
* @copyright Copyright (c) 2025  Eink (TOC)
* 
* @version 
* ----------------------------------------------------------------------------
* Date          |  Version  |    Author         | Description
* ----------------------------------------------------------------------------
* 2025.04.22    |   2.0     |   Simon Huang     | New release
* ----------------------------------------------------------------------------
* 2025.05.24    |   2.1     |   Simon Huang     | Move out SPI command/data function
* 2025.05.26    |   2.1     |   Simon Huang     | Dynamic LUT, use malloc() to allocate LUT size
*               |           |                   | return false if failed 
*               |           |                   | enlarge the HEAP size to fit the WF LUT size 
*               |           |                   | HEAP setting can be found in stmxxxxx.s file
*               |           |                   |      Heap_Size      EQU     0x8000
* 2025.06.19    |   2.1.1   |   Simon Huang     | Expand to control 12-chips
*               |           |                   | 
* 2025.06.24    |   2.1.2   |   Simon Huang     | use array to simplify display/clean functions
*               |           |                   | 
* 2025.07.05    |   2.1.2   |   Simon Huang     | display function can assign from chip A to chip B
*               |           |                   | change WF frame rate delay function from DELAY_1US()
*               |           |                   | To IST7400_delay_one_frame_time_in_Display()
*               |           |                   | To IST7400_delay_one_frame_time_in_CleanWF()
*               |           |                   | 
* 2025.07.08    |   2.2.0   |   Simon Huang     | Use Chunky LUT to reduce RAM size
*               |           |                   | 
* ----------------------------------------------------------------------------
*/

#ifndef __IST7400_SWTCON_H__
#define __IST7400_SWTCON_H__

#endif


//-------------------------------------------
//- color index, from 0 to 15
//- if color index is set to be 33, then output GND
//- if color index is set to be 55, then output HI-Z
//-
#define COLOR_INDEX_00 	0
#define COLOR_INDEX_01 	1
#define COLOR_INDEX_02 	2
#define COLOR_INDEX_03 	3
#define COLOR_INDEX_04 	4
#define COLOR_INDEX_05 	5
#define COLOR_INDEX_06 	6
#define COLOR_INDEX_07 	7
#define COLOR_INDEX_08 	8
#define COLOR_INDEX_09 	9
#define COLOR_INDEX_10 	10
#define COLOR_INDEX_11 	11
#define COLOR_INDEX_12 	12
#define COLOR_INDEX_13 	13
#define COLOR_INDEX_14 	14
#define COLOR_INDEX_15 	15
#define COLOR_COMM		33
#define COLOR_HIZ		55

extern "C" unsigned const char S2200LUT[];

extern "C" void DELAY_SPI_SIGNAL(void); // add to delay SPI speed
extern "C" void DELAY_1US(void); // add for reference

extern "C" void IST7400_delay_one_frame_time_in_Display(void); // add for reference
extern "C" void IST7400_delay_one_frame_time_in_CleanWF(void); // add for reference

// set SDA as input or output function
extern "C" void IST7400_Set_SDA_Pin_Output(void);
extern "C" void IST7400_Set_SDA_Pin_Input(void);


extern "C" void IST7400_RSTN_H(void);
extern "C" void IST7400_RSTN_L(void);

extern "C" void IST7400_CSB_H(unsigned char u8ChipNo);
extern "C" void IST7400_CSB_L(unsigned char u8ChipNo);

extern "C" void IST7400_SDA_H(void);
extern "C" void IST7400_SDA_L(void);

extern "C" void IST7400_SCL_H(void);
extern "C" void IST7400_SCL_L(void);

extern "C" void IST7400_LE_H(void);
extern "C" void IST7400_LE_L(void);

extern "C" void IST7400_DC_H(void);
extern "C" void IST7400_DC_L(void);

extern "C" void IST7400_COM_H(void);
extern "C" void IST7400_COM_L(void);

extern "C" unsigned char IST7400_READ_BUSYN(void);

extern "C" void SPI_COMMAND(unsigned char u8ChipNo,unsigned char dat);
extern "C" void SPI_DATA(unsigned char u8ChipNo,unsigned char dat);
extern "C" unsigned char SPI_GET_DATA(unsigned char u8ChipNo);

#ifdef __IST7400_C__
#define __IST7400_EXTERN__
#else 
#define __IST7400_EXTERN__ extern "C"
#endif

//-------------------------------------------------
//- variables begin --------------------------------
//-------------------------------------------------

//-
//------------------------------------------------------------------------
//- IST7400 initial settings
//------------------------------------------------------------------------

//--------------------------------------------------------
//- VH/VL voltage setting
//- the target voltage of boost circuits
//- 0 : 27.5V 
//- 1 : 24.5V 
//- 2 : 20.5V 
//- 3 : 16.5V 
//-
__IST7400_EXTERN__ unsigned char BOOST_VOLTAGE_VH_VL_LEVEL;// 0 // default setting 0
//-
//--------------------------------------------------------

//--------------------------------------------------------
//- VPNx voltage offset setting
//- the offset voltage of each output voltage
//- 0x00 : +0.0V 
//- 0x01 : +0.1V 
//- 0x02 : +0.2V 
//- 0x03 : +0.3V 
//- 0x04 : +0.4V 
//- 0x05 : +0.5V 
//- 0x81 : -0.1V 
//- 0x82 : -0.2V 
//- 0x83 : -0.3V 
//- 0x84 : -0.4V 
//- 0x85 : -0.5V 
//-
//-
__IST7400_EXTERN__ unsigned char VP3_OFFSET_VOLTAGE; // 0 // default setting 0
__IST7400_EXTERN__ unsigned char VP2_OFFSET_VOLTAGE; // 0 // default setting 0
__IST7400_EXTERN__ unsigned char VP1_OFFSET_VOLTAGE; // 0 // default setting 0
__IST7400_EXTERN__ unsigned char VN3_OFFSET_VOLTAGE; // 0 // default setting 0
__IST7400_EXTERN__ unsigned char VN2_OFFSET_VOLTAGE; // 0 // default setting 0
__IST7400_EXTERN__ unsigned char VN1_OFFSET_VOLTAGE; // 0 // default setting 0
//-
//--------------------------------------------------------

//--------------------------------------------------------
//- CPCK : PWH setting
//- adjust the sampling frequency of VPN3/VPN2/VPN1 clamping
//- high level time (125ns * n) : sampling time (0x00~0xFF)
//- low  level time (125ns * n) : no sampling time (0x00~0xFF)
//-
__IST7400_EXTERN__ unsigned char CPCK_PWHP3; // default setting: 0x08
__IST7400_EXTERN__ unsigned char CPCK_PWL;   // default setting: 0x08
__IST7400_EXTERN__ unsigned char CPCK_PWHN3; // default setting: 0x08
__IST7400_EXTERN__ unsigned char CPCK_PWHP2; // default setting: 0x08
__IST7400_EXTERN__ unsigned char CPCK_PWHN2; // default setting: 0x08
__IST7400_EXTERN__ unsigned char CPCK_PWHP1; // default setting: 0x08
__IST7400_EXTERN__ unsigned char CPCK_PWHN1; // default setting: 0x08
//-
//--------------------------------------------------------

//--------------------------------------------------------
//- Boost : PWM High/Low time setting
//- four phase : phase A,B,C,D
//- high level time (125ns * n) : PHASE_x_HIGH_TIME (0x00~0xFF)
//- low  level time (125ns * n) : PHASE_x_LOW_TIME (0x00~0xFF)
//-
__IST7400_EXTERN__ unsigned char PHASE_A_HIGH_TIME;// 	0x0e // default setting: 0x01
__IST7400_EXTERN__ unsigned char PHASE_A_LOW_TIME; // 	0x0f // default setting: 0x03
__IST7400_EXTERN__ unsigned char PHASE_B_HIGH_TIME;// 	0x0f // default setting: 0x03
__IST7400_EXTERN__ unsigned char PHASE_B_LOW_TIME; // 	0x14 // default setting: 0x10
__IST7400_EXTERN__ unsigned char PHASE_C_HIGH_TIME;// 	0x17 // default setting: 0x04
__IST7400_EXTERN__ unsigned char PHASE_C_LOW_TIME; // 	0x0f // default setting: 0x20
__IST7400_EXTERN__ unsigned char PHASE_D_HIGH_TIME;// 	0x1e // default setting: 0x06
__IST7400_EXTERN__ unsigned char PHASE_D_LOW_TIME; // 	0x05 // default setting: 0x20
//-
//--------------------------------------------------------

//--------------------------------------------------------
//- Boost : soft-start time setting
//- 3 phases : phase A,B,C
//- 0 : 10ms (default)
//- 1 : 20ms
//- 2 : 30ms
//- 3 : 40ms
//-
__IST7400_EXTERN__ unsigned char PHASE_A_SOFT_START_TIME; // default setting: 10ms
__IST7400_EXTERN__ unsigned char PHASE_B_SOFT_START_TIME; // default setting: 10ms
__IST7400_EXTERN__ unsigned char PHASE_C_SOFT_START_TIME; // default setting: 10ms
//-
//--------------------------------------------------------

//--------------------------------------------------------
//- Boost : VPx / VNx soft start time setting
//- 6 phases : phase VP3->VN3->VP2->VN2->VP1->VN1->Phase D
//- 0 : 10ms (default)
//- 1 : 20ms
//- n : (n+1)*10ms
//- 7 : 80ms
//-
__IST7400_EXTERN__ unsigned char VP3_SOFT_START_TIME; // default setting: 10ms
__IST7400_EXTERN__ unsigned char VN3_SOFT_START_TIME; // default setting: 10ms
__IST7400_EXTERN__ unsigned char VP2_SOFT_START_TIME; // default setting: 10ms
__IST7400_EXTERN__ unsigned char VN2_SOFT_START_TIME; // default setting: 10ms
__IST7400_EXTERN__ unsigned char VP1_SOFT_START_TIME; // default setting: 10ms
__IST7400_EXTERN__ unsigned char VN1_SOFT_START_TIME; // default setting: 10ms
//-
//--------------------------------------------------------

//--------------------------------------------------------
//- output voltage driving force setting
//- there are 4 kinds of thrust
//- 0 : small 
//- 1 : medium
//- 2 : large 
//- 3 : extra large
//-
__IST7400_EXTERN__ unsigned char  VP3_VOLTAGE_DRIVING_FORCE; // 	3 // default setting 1
__IST7400_EXTERN__ unsigned char  VN3_VOLTAGE_DRIVING_FORCE; // 	3 // default setting 1
__IST7400_EXTERN__ unsigned char  VP2_VOLTAGE_DRIVING_FORCE; // 	3 // default setting 1
__IST7400_EXTERN__ unsigned char  VN2_VOLTAGE_DRIVING_FORCE; // 	3 // default setting 1
__IST7400_EXTERN__ unsigned char  VP1_VOLTAGE_DRIVING_FORCE; // 	3 // default setting 1
__IST7400_EXTERN__ unsigned char  VN1_VOLTAGE_DRIVING_FORCE; // 	3 // default setting 1
//-
//--------------------------------------------------------
//--------------------------------------------------------
//- output voltage bidirectional setting
//- there are 4 kinds of hysteresis zone 
//- 0 : hysteresis zone small 
//- 1 : hysteresis zone medium (default)
//- 2 : hysteresis zone large  
//- 3 : hysteresis zone extra large
//-
__IST7400_EXTERN__ unsigned char  VL_VOLTAGE_HYSTERESIS_ZONE; // default setting 1
__IST7400_EXTERN__ unsigned char  VP3_VOLTAGE_HYSTERESIS_ZONE; // default setting 1
__IST7400_EXTERN__ unsigned char  VN3_VOLTAGE_HYSTERESIS_ZONE; // default setting 1
__IST7400_EXTERN__ unsigned char  VP2_VOLTAGE_HYSTERESIS_ZONE; // default setting 1
__IST7400_EXTERN__ unsigned char  VN2_VOLTAGE_HYSTERESIS_ZONE; // default setting 1
__IST7400_EXTERN__ unsigned char  VP1_VOLTAGE_HYSTERESIS_ZONE; // default setting 1
__IST7400_EXTERN__ unsigned char  VN1_VOLTAGE_HYSTERESIS_ZONE; // default setting 1
//-
//--------------------------------------------------------
//--------------------------------------------------------
//- discharge enable flage setting when turn-off boost
//- 
//- 0 : disable discharge function 
//- 1 : enable discharge function
//-
__IST7400_EXTERN__ unsigned char  VH_VL_DISCHARGE_ENABLE;// 	0 // default setting 1
__IST7400_EXTERN__ unsigned char  VP3__DISCHARGE_ENABLE; // 	1 // default setting 1
__IST7400_EXTERN__ unsigned char  VN3__DISCHARGE_ENABLE; // 	1 // default setting 1
__IST7400_EXTERN__ unsigned char  VP2__DISCHARGE_ENABLE; // 	1 // default setting 1
__IST7400_EXTERN__ unsigned char  VN2__DISCHARGE_ENABLE; // 	1 // default setting 1
__IST7400_EXTERN__ unsigned char  VP1__DISCHARGE_ENABLE; // 	1 // default setting 1
__IST7400_EXTERN__ unsigned char  VN1__DISCHARGE_ENABLE; // 	1 // default setting 1
//-
//--------------------------------------------------------

//--------------------------------------------------------
//- Boost : VPNx turn-off sequence time setting
//- 4 phases : phase VP1_VN1 -> VP2_VN2 -> VP3_VN3 -> VH_VL
//- 0 : 20ms (default)
//- 1 : 40ms
//- 2 : 60ms
//- 3 : 80ms
//-
__IST7400_EXTERN__ unsigned char VH_VL_POWER_OFF_TIME;   // default setting: 20ms
__IST7400_EXTERN__ unsigned char VP3_VN3_POWER_OFF_TIME; // default setting: 20ms
__IST7400_EXTERN__ unsigned char VP2_VN2_POWER_OFF_TIME; // default setting: 20ms
__IST7400_EXTERN__ unsigned char VP1_VN1_POWER_OFF_TIME; // default setting: 20ms
//-
//--------------------------------------------------------
//--------------------------------------------------------
//- variables end ---------------------------------
//--------------------------------------------------------

/*-------------------------------------------------*/
/* functions begin --------------------------------*/
/*-------------------------------------------------*/

//======================================================
// Function 	: assign color to one specified segment
//	Parameter	: u8ChipNo, u8Seg , u8Color
//		u8ChipNo    : the chip selected by CSB[u8ChipNo]
//		u8Seg       : segment number 0~63
//		u8Color     : color number
//			0 -> COLOR01
//			1 -> COLOR02
//			2 -> COLOR03
//			3 -> COLOR04
//			4 -> COLOR05
//			. -> .....
//			33 -> common
//			55 -> Hi-Z
//=======================================================	
__IST7400_EXTERN__ void IST7400_Assign_Segment_Color(unsigned char u8ChipNo,unsigned char u8Seg,unsigned char u8Color);
__IST7400_EXTERN__ void IST7400_Assign_Segment_Color_Pipeline(unsigned char u8ChipNo,unsigned char u8Seg,unsigned char u8Color,int iPipeLineDelayFrame);

//=======================================================
// Function    : reset IST7400 IC
//=======================================================
__IST7400_EXTERN__ void IST7400_Reset(unsigned char u8ChipNo);

//=======================================================
// Function    : read signal of BUSYN
//=======================================================
__IST7400_EXTERN__ unsigned char IST7400_Read_BusyPin_Status(void);

//=======================================================
// Function    : turn on/off Boost
//       u8ChipNo    : send commmand to the chip selected by CSB[u8ChipNo]
//=======================================================
__IST7400_EXTERN__ void IST7400_Boost_On(unsigned char u8ChipNo);

__IST7400_EXTERN__ void IST7400_Boost_Off(unsigned char u8ChipNo);

__IST7400_EXTERN__ void IST7400_Enter_DSLP(unsigned char u8ChipNo);

//=======================================================
// Function    : initialize IST7400 IC
//       u8ChipNo    : initial chip selected by CSB[u8ChipNo]
//=======================================================
__IST7400_EXTERN__ void IST7400_Initial(unsigned char u8ChipNo);

//=======================================================
// Function    : display segments color 
//       u8FromChipNoA  : CSB[A], starting chip's No.
//       u8ToChipNoB    : CSB[B], ending chip's No.
//=======================================================
__IST7400_EXTERN__ void IST7400_Display(unsigned char u8FromChipNoA, unsigned char u8ToChipNoB);


//=======================================================
// Function    : clean WF, used to clean EPD 
//       u8TotalChipNo  : chip's quantity, begin from 1
//=======================================================
__IST7400_EXTERN__ void IST7400_Clean_WF_Cascade_Chips(unsigned char u8TotalChipNo, unsigned char u8FrameLength, unsigned int u32CycleTime);

//=======================================================
// Function    : select WF temperature zone 
//=======================================================
__IST7400_EXTERN__ unsigned char IST7400_Set_Temperature_WF_Zone(unsigned char u8WfZone);

//=======================================================
// Function    : read temperature value 
//       u8ChipNo    : read temperature from chip selected by CSB[u8ChipNo]
//=======================================================
__IST7400_EXTERN__ unsigned char IST7400_Read_Temperature(unsigned char u8ChipNo);


//=======================================================
// Function    : read chip's version 
//       u8ChipNo    : read ID from chip selected by CSB[u8ChipNo]
//       u8Chip_ID   : returned ID
//=======================================================
__IST7400_EXTERN__ void IST7400_Read_ID(unsigned char u8ChipNo, unsigned char *u8Chip_ID);

/*-------------------------------------------------*/
/* functions end ----------------------------------*/
/*-------------------------------------------------*/
