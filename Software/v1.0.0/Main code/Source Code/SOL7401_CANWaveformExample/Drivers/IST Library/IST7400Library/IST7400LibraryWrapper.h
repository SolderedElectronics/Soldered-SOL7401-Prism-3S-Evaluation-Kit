/**
 **************************************************
 * @file        IST7400LibraryWrapper.h
 * @brief       Header file for the IST7400 precompiled
 *              library and it's external defined functions
 *              and variables. They are shared between original
 *              IST7400 library and C++ wrapper one.
 *
 * @authors     Borna Biro for Soldered Engineering
 * @date        2025-08-27
 ***************************************************/
// Add a headerguard to prevent multiple inclusions.
#ifndef __IST7400_LIBRARY_WRAPPER_H__
#define __IST7400_LIBRARY_WRAPPER_H__

// Add STM32 HAL library to this file.
#include "stm32h5xx_hal.h"

// Add main IST7400 library header file.
#include "librarySource/IST7400.h"

// Add the IST7400 C++ wrapper library header file. 
#include "IST7400Library.h"

// Instrumentation (declared in IST7400Library.h). Updated by the SPI and frame-delay functions
// below, so the application can see how much data and time a refresh sends to the IST chips.
volatile uint32_t g_istSpiBytes = 0;
volatile uint64_t g_istSpiCycles = 0;
volatile uint32_t g_istFrames = 0;
volatile uint32_t g_istFrameOverruns = 0;

/**
 * @brief   Initializes the IST7400 with the specified parameters.
 * 
 */
void IST7400_Init_Library_Wrapper()
{
    BOOST_VOLTAGE_VH_VL_LEVEL = 0; //0:27.5V,1:24.5V,2:20.5V,3:16.5V
    //-
    PHASE_A_HIGH_TIME = 14;
    PHASE_A_LOW_TIME = 15;
    PHASE_B_HIGH_TIME = 15;
    PHASE_B_LOW_TIME = 20;
    PHASE_C_HIGH_TIME = 23;
    PHASE_C_LOW_TIME = 15;
    PHASE_D_HIGH_TIME = 15;
    PHASE_D_LOW_TIME = 14;
    //-
    PHASE_A_SOFT_START_TIME = 3; // default setting: 10ms
    PHASE_B_SOFT_START_TIME = 3; // default setting: 10ms
    PHASE_C_SOFT_START_TIME = 3; // default setting: 10ms
    //-
    VP3_SOFT_START_TIME = 0; // default setting: 10ms
    VN3_SOFT_START_TIME = 0; // default setting: 10ms
    VP2_SOFT_START_TIME = 0; // default setting: 10ms
    VN2_SOFT_START_TIME = 0; // default setting: 10ms
    VP1_SOFT_START_TIME = 0; // default setting: 10ms
    VN1_SOFT_START_TIME = 0; // default setting: 10ms
    //-
    CPCK_PWHP3 = 20; // default setting: 0x08
    CPCK_PWL = 50;   // default setting: 0x08
    CPCK_PWHN3 = 20; // default setting: 0x08
    CPCK_PWHP2 = 10; // default setting: 0x08
    CPCK_PWHN2 = 10; // default setting: 0x08
    CPCK_PWHP1 = 5; // default setting: 0x08
    CPCK_PWHN1 = 5; // default setting: 0x08
    //-
    VP3_VOLTAGE_DRIVING_FORCE = 1; // default setting 1
    VN3_VOLTAGE_DRIVING_FORCE = 1; // default setting 1
    VP2_VOLTAGE_DRIVING_FORCE = 1; // default setting 1
    VN2_VOLTAGE_DRIVING_FORCE = 1; // default setting 1
    VP1_VOLTAGE_DRIVING_FORCE = 1; // default setting 1
    VN1_VOLTAGE_DRIVING_FORCE = 1; // default setting 1
    //-
    VL_VOLTAGE_HYSTERESIS_ZONE = 3; // default setting 1
    VP3_VOLTAGE_HYSTERESIS_ZONE = 3; // default setting 1
    VN3_VOLTAGE_HYSTERESIS_ZONE = 3; // default setting 1
    VP2_VOLTAGE_HYSTERESIS_ZONE = 3; // default setting 1
    VN2_VOLTAGE_HYSTERESIS_ZONE = 3; // default setting 1
    VP1_VOLTAGE_HYSTERESIS_ZONE = 3; // default setting 1
    VN1_VOLTAGE_HYSTERESIS_ZONE = 3; // default setting 1
    //-
    VH_VL_DISCHARGE_ENABLE = 0; // default setting 1
    VP3__DISCHARGE_ENABLE = 1; // default setting 1
    VN3__DISCHARGE_ENABLE = 1; // default setting 1
    VP2__DISCHARGE_ENABLE = 1; // default setting 1
    VN2__DISCHARGE_ENABLE = 1; // default setting 1
    VP1__DISCHARGE_ENABLE = 1; // default setting 1
    VN1__DISCHARGE_ENABLE = 1; // default setting 1
    //-
    VH_VL_POWER_OFF_TIME = 0; // default setting 0
    VP3_VN3_POWER_OFF_TIME = 0; // default setting 0
    VP2_VN2_POWER_OFF_TIME = 0; // default setting 0
    VP1_VN1_POWER_OFF_TIME = 0; // default setting 0
    //-
    VP3_OFFSET_VOLTAGE = 0x29; // default setting 0
    VP2_OFFSET_VOLTAGE = 0x0D; // default setting 0
    VP1_OFFSET_VOLTAGE = 0x01; // default setting 0
    VN3_OFFSET_VOLTAGE = 0x25; // default setting 0
    VN2_OFFSET_VOLTAGE = 0x21; // default setting 0
    VN1_OFFSET_VOLTAGE = 0x00; // default setting 0
}

//-------------------------------------
//- add to delay SPI speed
//-
extern void DELAY_SPI_SIGNAL(void)
{
    unsigned int time = 1;
    while(time--);
}
//-------------------------------------
//- add to reference delay time
//-
extern void Delay_ms(unsigned int time)
{
    HAL_Delay(time);
}

//-------------------------------------
//- add to reference delay time
//-
extern void DELAY_100US(void)
{
    // Timer runs at IST7400_TIMER_FREQ_HZ. Counter is 16-bit, so compare in uint16_t to handle the wrap.
    uint16_t _counterCapture = (uint16_t)__HAL_TIM_GET_COUNTER(IST7400::getInstance()->_timerPtr);
    while ((uint16_t)(__HAL_TIM_GET_COUNTER(IST7400::getInstance()->_timerPtr) - _counterCapture) < IST7400_TICKS_100US);
}
//-------------------------------------
//- add to reference delay time
//- fine tune this delay function
//-   to fit the WF frame rate
//-------------------------------------
extern "C" void DELAY_1US(void)
{
    // Timer runs at IST7400_TIMER_FREQ_HZ. Counter is 16-bit, so compare in uint16_t to handle the wrap.
    uint16_t _counterCapture = (uint16_t)__HAL_TIM_GET_COUNTER(IST7400::getInstance()->_timerPtr);
    while ((uint16_t)(__HAL_TIM_GET_COUNTER(IST7400::getInstance()->_timerPtr) - _counterCapture) < IST7400_TICKS_1US);
}
//-------------------------------------
//- add to reference delay time
//- fine tune this delay function
//-   to fit the WF frame rate
//-------------------------------------
// Called by IST7400_Display() right after every latch (LE). Per frame the library does:
//   [LUT lookup + SPI to all chips] -> latch -> this delay -> next frame ...
// Latch-to-latch time = this wait + the work of the next frame. The work is nearly constant
// (same number of bytes every frame), so the wait is the frame period minus the work measured
// for the frame that just finished. Measured with the DWT cycle counter (32-bit, fine for
// intervals below ~42 s).
static uint32_t s_frameWorkStart = 0;    // DWT count when the previous wait ended.
static bool     s_frameTimingValid = false;

extern void IST7400_delay_one_frame_time_in_Display(void)
{
    g_istFrames++;

    // Make sure the cycle counter is running (the application normally enables it already).
    if ((DWT->CTRL & DWT_CTRL_CYCCNTENA_Msk) == 0U)
    {
        CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
        DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    }

    const uint32_t cyclesPerUs = SystemCoreClock / 1000000UL;
    const uint32_t period = IST7400_FRAME_PERIOD_US * cyclesPerUs;
    const uint32_t now = DWT->CYCCNT;
    const uint32_t work = now - s_frameWorkStart;
    uint32_t wait;

    if (!s_frameTimingValid || work > 10U * period)
    {
        // First frame of a refresh: no work measurement yet, use the old fixed delay.
        wait = IST7400_FIRST_FRAME_DELAY_US * cyclesPerUs;
    }
    else if (work >= period)
    {
        // Lookup + SPI alone took longer than the frame period. Do not wait at all.
        wait = 0;
        g_istFrameOverruns++;
    }
    else
    {
        wait = period - work;
    }

    while ((uint32_t)(DWT->CYCCNT - now) < wait)
    {
    }

    s_frameWorkStart = DWT->CYCCNT;
    s_frameTimingValid = true;
}
//-------------------------------------
//- add to reference delay time
//- fine tune this delay function
//-   to fit the WF frame rate
//-------------------------------------
extern void IST7400_delay_one_frame_time_in_CleanWF(void)
{
    for (int i = 0; i <= 178; ++i)
    {
        DELAY_100US();
    }
}


//--------------------------------------------------------------------------
//- set SDA pin as Output / Input
//-
extern void IST7400_Set_SDA_Pin_Output(void)
{
    IST7400::getInstance()->configMcuGpioAsOutput(IST7400::getInstance()->_sdaPortInternal, IST7400::getInstance()->_sdaPinInternal);
}

void IST7400_Set_SDA_Pin_Input(void)
{
    IST7400::getInstance()->configMcuGpioAsInput(IST7400::getInstance()->_sdaPortInternal, IST7400::getInstance()->_sdaPinInternal);
}

//--------------------------------------------------------------------------
//- set GPIO high/low functions
//-     used by SWTCON library
//-     pins : RESET, CSB, SDA, SCL, LE, DC, COM
void IST7400_RSTN_H(void)
{
    HAL_GPIO_WritePin(IST7400::getInstance()->_rstPortInternal, IST7400::getInstance()->_rstPinInternal, GPIO_PIN_SET);
}

void IST7400_RSTN_L(void)
{
    HAL_GPIO_WritePin(IST7400::getInstance()->_rstPortInternal, IST7400::getInstance()->_rstPinInternal, GPIO_PIN_RESET);
}

void IST7400_CSB_H(unsigned char u8ChipNo)
{
    HAL_GPIO_WritePin(IST7400::getInstance()->_csPortInternal[u8ChipNo], IST7400::getInstance()->_csPinInternal[u8ChipNo], GPIO_PIN_SET);
}

void IST7400_CSB_L(unsigned char u8ChipNo)
{
    HAL_GPIO_WritePin(IST7400::getInstance()->_csPortInternal[u8ChipNo], IST7400::getInstance()->_csPinInternal[u8ChipNo], GPIO_PIN_RESET);
}

void IST7400_SDA_H(void)
{
    HAL_GPIO_WritePin(IST7400::getInstance()->_sdaPortInternal, IST7400::getInstance()->_sdaPinInternal, GPIO_PIN_SET);
}

void IST7400_SDA_L(void)
{
    HAL_GPIO_WritePin(IST7400::getInstance()->_sdaPortInternal, IST7400::getInstance()->_sdaPinInternal, GPIO_PIN_RESET);
}

void IST7400_SCL_H(void)
{
    HAL_GPIO_WritePin(IST7400::getInstance()->_sclPortInternal, IST7400::getInstance()->_sclPinInternal, GPIO_PIN_SET);
}

void IST7400_SCL_L(void)
{
    HAL_GPIO_WritePin(IST7400::getInstance()->_sclPortInternal, IST7400::getInstance()->_sclPinInternal, GPIO_PIN_RESET);
}

void IST7400_LE_H(void)
{
    HAL_GPIO_WritePin(IST7400::getInstance()->_lePortInternal, IST7400::getInstance()->_lePinInternal, GPIO_PIN_SET);
}

void IST7400_LE_L(void)
{
    HAL_GPIO_WritePin(IST7400::getInstance()->_lePortInternal, IST7400::getInstance()->_lePinInternal, GPIO_PIN_RESET);
}

void IST7400_DC_H(void)
{
    HAL_GPIO_WritePin(IST7400::getInstance()->_a0PortInternal, IST7400::getInstance()->_a0PinInternal, GPIO_PIN_SET);
}

void IST7400_DC_L(void)
{
    HAL_GPIO_WritePin(IST7400::getInstance()->_a0PortInternal, IST7400::getInstance()->_a0PinInternal, GPIO_PIN_RESET);
}

void IST7400_COM_H(void)
{
    HAL_GPIO_WritePin(IST7400::getInstance()->_pwrPortInternal, IST7400::getInstance()->_pwrPinInternal, GPIO_PIN_SET);
}

void IST7400_COM_L(void)
{
    HAL_GPIO_WritePin(IST7400::getInstance()->_pwrPortInternal, IST7400::getInstance()->_pwrPinInternal, GPIO_PIN_RESET);
}

//--------------------------------------------------------------------------
//- read busy pin's status function
//-     used by SWTCON library
//-
unsigned char IST7400_READ_BUSYN(void)
{
        return HAL_GPIO_ReadPin(IST7400::getInstance()->_busyNPortInternal, IST7400::getInstance()->_busyNPinInternal);
}

//--------------------------------------------------------------------------
//- read SDA pin function
//-     used by SWTCON library
//-
unsigned char IST7400_READ_SDA(void)
{
        return HAL_GPIO_ReadPin(IST7400::getInstance()->_sdaPortInternal, IST7400::getInstance()->_sdaPinInternal);
}

//--------------------------------------------------------------------------
//- SPI function
//-     used by SWTCON library
//-     command byte with DC signal low
//-
void SPI_COMMAND(unsigned char u8ChipNo,unsigned char dat)
{
    unsigned char i;
    const uint32_t _spiStart = DWT->CYCCNT;

    IST7400_CSB_L(u8ChipNo);

    IST7400_DC_L();

    for (i = 0; i < 8; i++)
    {
        if (dat & 0x80)
        {
            IST7400_SDA_H();
        }
        else
        {
            IST7400_SDA_L();
        }
        DELAY_SPI_SIGNAL();
        IST7400_SCL_H();
        DELAY_SPI_SIGNAL();
        IST7400_SCL_L();
        dat = dat << 1;
    }
    IST7400_SDA_L();
    DELAY_SPI_SIGNAL();

    IST7400_CSB_H(u8ChipNo);
        DELAY_SPI_SIGNAL();

    g_istSpiBytes++;
    g_istSpiCycles += DWT->CYCCNT - _spiStart;
}

//--------------------------------------------------------------------------
//- SPI function
//-     used by SWTCON library
//-     data byte with DC signal high
//-
void SPI_DATA(unsigned char u8ChipNo,unsigned char dat)
{
    unsigned char i;
    const uint32_t _spiStart = DWT->CYCCNT;

    IST7400_CSB_L(u8ChipNo);

    IST7400_DC_H();

    for (i = 0; i < 8; i++)
    {
        if (dat & 0x80)
        {
            IST7400_SDA_H();
        }
        else
        {
            IST7400_SDA_L();
        }
        DELAY_SPI_SIGNAL();
        IST7400_SCL_H();
        DELAY_SPI_SIGNAL();
        IST7400_SCL_L();
        dat = dat << 1;
    }
    IST7400_SDA_L();
    DELAY_SPI_SIGNAL();

    IST7400_CSB_H(u8ChipNo);
        DELAY_SPI_SIGNAL();

    g_istSpiBytes++;
    g_istSpiCycles += DWT->CYCCNT - _spiStart;
}


//--------------------------------------------------------------------------
//- SPI function
//-     used by SWTCON library
//-     read data byte with DC signal high
//-
unsigned char SPI_GET_DATA(unsigned char u8ChipNo)
{
    int i;
    unsigned char DATA_BUF = 0x00;

    IST7400_CSB_L(u8ChipNo);

    IST7400_DC_H();

    // set SDA as input
    IST7400_Set_SDA_Pin_Input();

    DELAY_SPI_SIGNAL();
    for (i = 0; i < 8; i++)
    {
        DATA_BUF = DATA_BUF << 1;
        DELAY_SPI_SIGNAL();
        IST7400_SCL_H();
        if (IST7400_READ_SDA()) DATA_BUF |= 0x01;
        DELAY_SPI_SIGNAL();
        IST7400_SCL_L();
    }
    // set SDA as output
    IST7400_Set_SDA_Pin_Output();

    IST7400_SDA_L();
    DELAY_SPI_SIGNAL();

    IST7400_CSB_H(u8ChipNo);
    DELAY_SPI_SIGNAL();

    return DATA_BUF;
}

#endif
