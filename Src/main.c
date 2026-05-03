#include "stm32f10x.h"
#include "config.h"
#include "gpio_config.h"
#include "soft_i2c.h"
#include "bh1750.h"
#include "dht22.h"
#include "mhz19.h"
#include "photosynthesis.h"
#include "control.h"
#include "eeprom.h"
#include "hmi_display.h"

#define TASK_SENSOR_INTERVAL      1000
#define TASK_CONTROL_INTERVAL     500
#define TASK_DISPLAY_INTERVAL     200
#define TASK_HOUR_CHECK_INTERVAL  60000

#define VALVE_FLOW_RATE           10
#define HOUR_IN_MS                3600000

static uint32_t sensorTimer = 0;
static uint32_t controlTimer = 0;
static uint32_t displayTimer = 0;
static uint32_t hourCheckTimer = 0;
static uint32_t currentHour = 0;
static uint8_t lastHour = 0xFF;

static DHT22_Data_t dhtData;
static MH_Z19_Data_t mhzData;
static PhotoResult_t photoResult;

extern uint32_t uwTick;

static void NVIC_Configuration(void)
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
}

static void RCC_Configuration(void)
{
    ErrorStatus HSEStartUpStatus;
    
    RCC_DeInit();
    RCC_HSEConfig(RCC_HSE_ON);
    HSEStartUpStatus = RCC_WaitForHSEStartUp();
    
    if (HSEStartUpStatus == SUCCESS)
    {
        FLASH_PrefetchBufferCmd(FLASH_PrefetchBuffer_Enable);
        FLASH_SetLatency(FLASH_Latency_2);
        
        RCC_HCLKConfig(RCC_SYSCLK_Div1);
        RCC_PCLK2Config(RCC_HCLK_Div1);
        RCC_PCLK1Config(RCC_HCLK_Div2);
        
        RCC_PLLConfig(RCC_PLLSource_HSE_Div1, RCC_PLLMul_9);
        RCC_PLLCmd(ENABLE);
        
        while (RCC_GetFlagStatus(RCC_FLAG_PLLRDY) == RESET);
        
        RCC_SYSCLKConfig(RCC_SYSCLKSource_PLLCLK);
        
        while (RCC_GetSYSCLKSource() != 0x08);
    }
    
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);
}

static void SysTick_Configuration(void)
{
    if (SysTick_Config(SystemCoreClock / 1000))
    {
        while (1);
    }
    
    NVIC_SetPriority(SysTick_IRQn, 0);
}

static void Read_Sensors(void)
{
    uint8_t ret;
    float lux = 0.0f;
    
    ret = BH1750_ReadLight(&lux);
    if (ret == 0)
    {
        g_SystemStatus.lightLux = lux;
    }
    
    ret = DHT22_Read(&dhtData);
    if (ret == 0)
    {
        g_SystemStatus.temperature = dhtData.temperature;
        g_SystemStatus.humidity = dhtData.humidity;
    }
    
    ret = MH_Z19_Read(&mhzData);
    if (ret == 0)
    {
        g_SystemStatus.co2Concentration = mhzData.co2;
    }
}

static void Calculate_CO2_Target(void)
{
    g_SystemStatus.co2Target = Calculate_Optimal_CO2_Target(
        g_SystemConfig.cropType,
        g_SystemStatus.lightLux,
        g_SystemStatus.temperature,
        g_SystemConfig.lai
    );
}

static void Update_Control(void)
{
    Control_Process();
    
    Control_CO2_Update(g_SystemStatus.co2Concentration, g_SystemStatus.co2Target);
    
    Control_Window_Update(g_SystemStatus.temperature, g_SystemStatus.humidity);
}

static void Calculate_Efficiency(void)
{
    uint16_t co2_released = 0;
    uint16_t co2_consumed = 0;
    
    uint32_t release_time = Control_Get_CO2_Release_Time();
    co2_released = (uint16_t)((release_time / 1000) * VALVE_FLOW_RATE);
    
    if (g_SystemStatus.co2LastHour > 0)
    {
        if (g_SystemStatus.co2Concentration < g_SystemStatus.co2LastHour)
        {
            co2_consumed = g_SystemStatus.co2LastHour - g_SystemStatus.co2Concentration;
        }
    }
    
    g_SystemStatus.efficiency = Calculate_Efficiency(co2_released, co2_consumed, g_SystemStatus.lightLux);
}

static void Check_Hourly_Log(void)
{
    RTC_TimeTypeDef RTC_TimeStructure;
    
    currentHour = (uwTick / HOUR_IN_MS) % 24;
    
    if (lastHour != currentHour)
    {
        if (lastHour != 0xFF)
        {
            uint32_t hour_release = 0;
            float hour_efficiency = g_SystemStatus.efficiency;
            
            uint32_t release_time = Control_Get_CO2_Release_Time();
            hour_release = (release_time / 1000) * VALVE_FLOW_RATE;
            
            g_SystemStatus.dailyReleaseAmount += hour_release;
            
            EEPROM_SaveHourlyLog((uint8_t)lastHour, hour_release, hour_efficiency);
            
            Control_Reset_CO2_Release_Time();
        }
        
        lastHour = (uint8_t)currentHour;
        g_SystemStatus.co2LastHour = g_SystemStatus.co2Concentration;
    }
    
    if (currentHour == 0 && lastHour == 23)
    {
        DailyLog_t dailyLog;
        
        dailyLog.day = 1;
        dailyLog.month = 1;
        dailyLog.year = 2024;
        dailyLog.totalRelease = g_SystemStatus.dailyReleaseAmount;
        dailyLog.avgEfficiency = g_SystemStatus.efficiency;
        
        EEPROM_SaveDailyLog(0, &dailyLog);
        
        g_SystemStatus.totalReleaseAmount += g_SystemStatus.dailyReleaseAmount;
        EEPROM_SaveTotalAmount(g_SystemStatus.totalReleaseAmount);
        
        g_SystemStatus.dailyReleaseAmount = 0;
    }
}

static void Update_Display(void)
{
    HMI_Update_MainPage();
}

static void System_Init(void)
{
    RCC_Configuration();
    NVIC_Configuration();
    SysTick_Configuration();
    
    GPIO_Configuration();
    
    SystemConfig_Init();
    
    I2C_Init(&BH1750_I2C);
    I2C_Init(&EEPROM_I2C);
    
    BH1750_Init();
    DHT22_Init();
    MH_Z19_Init();
    Control_Init();
    Photosynthesis_Init();
    
    EEPROM_Init();
    EEPROM_LoadConfig();
    EEPROM_LoadTotalAmount(&g_SystemStatus.totalReleaseAmount);
    
    HMI_Init();
    Delay_ms(100);
    HMI_SetPage(PAGE_MAIN);
    
    GPIO_ResetBits(LED_STATUS_PORT, LED_STATUS_PIN);
}

int main(void)
{
    System_Init();
    
    while (1)
    {
        if (uwTick - sensorTimer >= TASK_SENSOR_INTERVAL)
        {
            sensorTimer = uwTick;
            Read_Sensors();
            Calculate_CO2_Target();
            
            Photosynthesis_Calculate(
                g_SystemConfig.cropType,
                g_SystemStatus.lightLux,
                g_SystemStatus.temperature,
                g_SystemConfig.lai,
                g_SystemStatus.co2Concentration,
                &photoResult
            );
        }
        
        if (uwTick - controlTimer >= TASK_CONTROL_INTERVAL)
        {
            controlTimer = uwTick;
            Update_Control();
            Calculate_Efficiency();
        }
        
        if (uwTick - displayTimer >= TASK_DISPLAY_INTERVAL)
        {
            displayTimer = uwTick;
            Update_Display();
            
            if (GPIO_ReadOutputDataBit(LED_STATUS_PORT, LED_STATUS_PIN))
                GPIO_ResetBits(LED_STATUS_PORT, LED_STATUS_PIN);
            else
                GPIO_SetBits(LED_STATUS_PORT, LED_STATUS_PIN);
        }
        
        if (uwTick - hourCheckTimer >= TASK_HOUR_CHECK_INTERVAL)
        {
            hourCheckTimer = uwTick;
            Check_Hourly_Log();
        }
    }
}

void HardFault_Handler(void)
{
    while (1);
}

void MemManage_Handler(void)
{
    while (1);
}

void BusFault_Handler(void)
{
    while (1);
}

void UsageFault_Handler(void)
{
    while (1);
}

void SVC_Handler(void)
{
}

void DebugMon_Handler(void)
{
}

void PendSV_Handler(void)
{
}
