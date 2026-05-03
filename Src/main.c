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
#include "esp8266.h"
#include "weather_api.h"
#include "precharge.h"
#include "co2_distribution.h"
#include "fan_control.h"

#define TASK_SENSOR_INTERVAL      1000
#define TASK_CONTROL_INTERVAL     500
#define TASK_DISPLAY_INTERVAL     200
#define TASK_RTC_INTERVAL         1000
#define TASK_WEATHER_INTERVAL     3600000
#define TASK_DISTRIBUTION_INTERVAL 2000
#define TASK_PRECHARGE_INTERVAL   60000
#define TASK_FAN_INTERVAL         5000

#define CO2_CALIBRATION_INTERVAL  30000
#define GREENHOUSE_VOLUME         100.0f
#define CO2_RELEASE_FACTOR        0.001f

static uint32_t sensorTimer = 0;
static uint32_t controlTimer = 0;
static uint32_t displayTimer = 0;
static uint32_t rtcTimer = 0;
static uint32_t weatherTimer = 0;
static uint32_t distributionTimer = 0;
static uint32_t prechargeTimer = 0;
static uint32_t fanTimer = 0;

static uint8_t firstSensorRead = 1;
static uint16_t co2AtValveOpen = 0;
static uint32_t co2HistoryIndex = 0;

static float g_PlantAbsorptionRate = 0.0f;
static uint32_t g_PlantAbsorptionStartTime = 0;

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
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR | RCC_APB1Periph_BKP, ENABLE);
}

static void SysTick_Configuration(void)
{
    if (SysTick_Config(SystemCoreClock / 1000))
    {
        while (1);
    }
    
    NVIC_SetPriority(SysTick_IRQn, 0);
}

static void RTC_Configuration(void)
{
    NVIC_InitTypeDef NVIC_InitStructure;
    
    PWR_BackupAccessCmd(ENABLE);
    
    if (RCC_GetFlagStatus(RCC_FLAG_LSERDY) == RESET)
    {
        RCC_LSEConfig(RCC_LSE_ON);
        while (RCC_GetFlagStatus(RCC_FLAG_LSERDY) == RESET);
    }
    
    RCC_RTCCLKConfig(RCC_RTCCLKSource_LSE);
    RCC_RTCCLKCmd(ENABLE);
    
    RTC_WaitForSynchro();
    RTC_WaitForLastTask();
    
    RTC_SetPrescaler(32767);
    RTC_WaitForLastTask();
    
    if (BKP_ReadBackupRegister(BKP_DR1) != 0xA5A5)
    {
        RTC_SetCounter(0);
        RTC_WaitForLastTask();
        
        BKP_WriteBackupRegister(BKP_DR1, 0xA5A5);
    }
    
    NVIC_InitStructure.NVIC_IRQChannel = RTC_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 3;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
    
    RTC_ITConfig(RTC_IT_SEC, ENABLE);
    RTC_WaitForLastTask();
}

void RTC_GetDateTime(DateTime_t* datetime)
{
    uint32_t counter;
    uint32_t days, hours, minutes, seconds;
    uint32_t year = 2024, month = 1, day = 1;
    uint32_t remaining_days;
    const uint8_t month_days[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    uint8_t i;
    
    counter = RTC_GetCounter();
    
    days = counter / 86400;
    remaining_days = counter % 86400;
    hours = remaining_days / 3600;
    remaining_days = remaining_days % 3600;
    minutes = remaining_days / 60;
    seconds = remaining_days % 60;
    
    while (days >= 365)
    {
        if ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0))
        {
            if (days >= 366)
            {
                days -= 366;
                year++;
            }
            else
                break;
        }
        else
        {
            days -= 365;
            year++;
        }
    }
    
    for (i = 0; i < 12; i++)
    {
        uint8_t md = month_days[i];
        if (i == 1 && ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0)))
            md = 29;
            
        if (days < md)
        {
            month = i + 1;
            day = days + 1;
            break;
        }
        days -= md;
    }
    
    datetime->year = (uint16_t)year;
    datetime->month = (uint8_t)month;
    datetime->day = (uint8_t)day;
    datetime->hour = (uint8_t)hours;
    datetime->minute = (uint8_t)minutes;
    datetime->second = (uint8_t)seconds;
    
    uint32_t total_days = counter / 86400;
    datetime->weekDay = (uint8_t)((total_days + 5) % 7);
}

void RTC_SetDateTime(DateTime_t* datetime)
{
    uint32_t days = 0;
    uint32_t seconds;
    uint16_t y;
    uint8_t m;
    const uint8_t month_days[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    
    for (y = 2024; y < datetime->year; y++)
    {
        if ((y % 4 == 0 && y % 100 != 0) || (y % 400 == 0))
            days += 366;
        else
            days += 365;
    }
    
    for (m = 0; m < datetime->month - 1; m++)
    {
        uint8_t md = month_days[m];
        if (m == 1 && ((datetime->year % 4 == 0 && datetime->year % 100 != 0) || (datetime->year % 400 == 0)))
            md = 29;
        days += md;
    }
    
    days += datetime->day - 1;
    
    seconds = days * 86400 + datetime->hour * 3600 + datetime->minute * 60 + datetime->second;
    
    PWR_BackupAccessCmd(ENABLE);
    RTC_WaitForLastTask();
    RTC_SetCounter(seconds);
    RTC_WaitForLastTask();
}

static uint8_t RTC_IsDateTimeValid(DateTime_t* datetime)
{
    if (datetime->year < RTC_MIN_VALID_YEAR || datetime->year > RTC_MAX_VALID_YEAR)
    {
        return 0;
    }
    
    if (datetime->month < 1 || datetime->month > 12)
    {
        return 0;
    }
    
    if (datetime->day < 1 || datetime->day > 31)
    {
        return 0;
    }
    
    if (datetime->hour > 23 || datetime->minute > 59 || datetime->second > 59)
    {
        return 0;
    }
    
    return 1;
}

static void RTC_SetDefaultTime(void)
{
    DateTime_t defaultTime;
    
    defaultTime.year = 2024;
    defaultTime.month = 1;
    defaultTime.day = 1;
    defaultTime.hour = 0;
    defaultTime.minute = 0;
    defaultTime.second = 0;
    defaultTime.weekDay = 1;
    
    RTC_SetDateTime(&defaultTime);
}

static void RTC_ValidateAndFix(void)
{
    DateTime_t currentTime;
    uint8_t ret;
    
    RTC_GetDateTime(&currentTime);
    
    if (RTC_IsDateTimeValid(&currentTime))
    {
        EEPROM_SaveRTCTime(&currentTime);
        return;
    }
    
    ret = EEPROM_LoadRTCTime(&currentTime);
    if (ret == 0 && RTC_IsDateTimeValid(&currentTime))
    {
        RTC_SetDateTime(&currentTime);
        return;
    }
    
    RTC_SetDefaultTime();
    RTC_GetDateTime(&currentTime);
    EEPROM_SaveRTCTime(&currentTime);
}

static void Update_CO2_History(void)
{
    g_SystemStatus.co2History[co2HistoryIndex].co2Value = g_SystemStatus.co2Concentration;
    g_SystemStatus.co2History[co2HistoryIndex].timestamp = uwTick;
    
    co2HistoryIndex = (co2HistoryIndex + 1) % CO2_HISTORY_COUNT;
    g_SystemStatus.co2HistoryIndex = (uint8_t)co2HistoryIndex;
}

static float Calculate_CO2_Rate_Of_Change(void)
{
    uint8_t currentIdx;
    uint8_t oldestIdx;
    uint32_t timeDiff;
    int16_t co2Diff;
    float rate;
    
    currentIdx = (co2HistoryIndex - 1 + CO2_HISTORY_COUNT) % CO2_HISTORY_COUNT;
    oldestIdx = co2HistoryIndex;
    
    if (g_SystemStatus.co2History[oldestIdx].timestamp == 0)
    {
        return 0.0f;
    }
    
    timeDiff = g_SystemStatus.co2History[currentIdx].timestamp - g_SystemStatus.co2History[oldestIdx].timestamp;
    co2Diff = (int16_t)g_SystemStatus.co2History[currentIdx].co2Value - (int16_t)g_SystemStatus.co2History[oldestIdx].co2Value;
    
    if (timeDiff > 0)
    {
        rate = (float)co2Diff / (float)timeDiff * 1000.0f;
    }
    else
    {
        rate = 0.0f;
    }
    
    g_SystemStatus.co2RateOfChange = rate;
    return rate;
}

static void Update_Plant_Absorption_Rate(void)
{
    if (g_SystemStatus.lightLux >= NIGHT_MODE_LIGHT_THRESHOLD)
    {
        g_PlantAbsorptionRate = Calculate_Plant_CO2_Absorption_Rate(
            g_SystemConfig.cropType,
            g_SystemStatus.lightLux,
            g_SystemStatus.temperature,
            g_SystemConfig.lai,
            g_SystemStatus.co2Concentration,
            GREENHOUSE_VOLUME
        );
        
        if (g_PlantAbsorptionStartTime == 0)
        {
            g_PlantAbsorptionStartTime = uwTick;
        }
    }
    else
    {
        g_PlantAbsorptionRate = 0.0f;
        g_PlantAbsorptionStartTime = 0;
    }
}

static uint32_t Calculate_Actual_Release_Amount(void)
{
    float rate = Calculate_CO2_Rate_Of_Change();
    uint32_t releaseAmount = 0;
    uint32_t plantAbsorbedAmount = 0;
    
    if (g_SystemStatus.isValveOpen && co2AtValveOpen > 0)
    {
        int16_t co2Increase = (int16_t)g_SystemStatus.co2Concentration - (int16_t)co2AtValveOpen;
        
        if (co2Increase >= 0)
        {
            releaseAmount = (uint32_t)((float)co2Increase * CO2_RELEASE_FACTOR * GREENHOUSE_VOLUME);
        }
        
        if (g_PlantAbsorptionRate > 0.0f && g_PlantAbsorptionStartTime > 0)
        {
            uint32_t absorptionTime = uwTick - g_PlantAbsorptionStartTime;
            plantAbsorbedAmount = Calculate_Plant_CO2_Absorbed_Amount(g_PlantAbsorptionRate, absorptionTime);
        }
        
        releaseAmount += plantAbsorbedAmount;
    }
    
    g_SystemStatus.actualReleaseAmount = releaseAmount;
    return releaseAmount;
}

static void Start_CO2_Measurement(void)
{
    co2AtValveOpen = g_SystemStatus.co2Concentration;
}

static void Read_Sensors(void)
{
    uint8_t ret;
    float lux = 0.0f;
    DateTime_t currentTime;
    
    ret = BH1750_ReadLight(&lux);
    if (ret == 0)
    {
        g_SystemStatus.lightLux = lux;
    }
    
    RTC_GetDateTime(&currentTime);
    
    Control_Update_Night_Mode_With_Time(g_SystemStatus.lightLux, currentTime.hour);
    
    ret = DHT22_Read(&dhtData);
    if (ret == 0)
    {
        g_SystemStatus.temperature = dhtData.temperature;
        g_SystemStatus.humidity = dhtData.humidity;
    }
    
    ret = MH_Z19_Read(&mhzData);
    if (ret == 0)
    {
        if (firstSensorRead)
        {
            firstSensorRead = 0;
        }
        
        g_SystemStatus.co2Concentration = mhzData.co2;
        Update_CO2_History();
        Update_Plant_Absorption_Rate();
        Calculate_Actual_Release_Amount();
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
    uint8_t wasOpen = g_SystemStatus.isValveOpen;
    
    Control_Process();
    
    Control_CO2_Update(g_SystemStatus.co2Concentration, g_SystemStatus.co2Target);
    
    if (!wasOpen && g_SystemStatus.isValveOpen)
    {
        Start_CO2_Measurement();
    }
    
    Control_Window_Update(g_SystemStatus.temperature, g_SystemStatus.humidity);
}

static void Calculate_Efficiency(void)
{
    uint16_t co2_released = 0;
    uint16_t co2_consumed = 0;
    uint32_t actual_release;
    
    actual_release = Calculate_Actual_Release_Amount();
    
    uint32_t valid_release_time = Control_Get_Valid_Release_Time();
    
    if (actual_release > 0)
    {
        co2_released = (uint16_t)actual_release;
    }
    else if (valid_release_time > 0)
    {
        co2_released = (uint16_t)((valid_release_time / 1000) * 10);
    }
    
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
    DateTime_t currentTime;
    
    RTC_GetDateTime(&currentTime);
    
    g_SystemStatus.currentTime = currentTime;
    
    if (g_SystemStatus.lastLogHour != currentTime.hour)
    {
        if (g_SystemStatus.lastLogHour != 0xFF)
        {
            uint32_t hour_release = 0;
            float hour_efficiency = g_SystemStatus.efficiency;
            
            uint32_t actual_release = Calculate_Actual_Release_Amount();
            uint32_t valid_release_time = Control_Get_Valid_Release_Time();
            
            if (actual_release > 0)
            {
                hour_release = actual_release;
            }
            else
            {
                hour_release = (valid_release_time / 1000) * 10;
            }
            
            g_SystemStatus.dailyReleaseAmount += hour_release;
            
            EEPROM_SaveHourlyLog(g_SystemStatus.lastLogHour, hour_release, hour_efficiency);
            
            Control_Reset_Valid_Release_Time();
            Control_Reset_CO2_Release_Time();
        }
        
        g_SystemStatus.lastLogHour = currentTime.hour;
        g_SystemStatus.co2LastHour = g_SystemStatus.co2Concentration;
    }
    
    if (g_SystemStatus.lastLogDay != currentTime.day)
    {
        if (g_SystemStatus.lastLogDay != 0xFF)
        {
            DailyLog_t dailyLog;
            
            dailyLog.day = g_SystemStatus.lastLogDay;
            dailyLog.month = g_SystemStatus.currentTime.month;
            dailyLog.year = g_SystemStatus.currentTime.year;
            dailyLog.totalRelease = g_SystemStatus.dailyReleaseAmount;
            dailyLog.avgEfficiency = g_SystemStatus.efficiency;
            
            EEPROM_SaveDailyLog(0, &dailyLog);
            
            g_SystemStatus.totalReleaseAmount += g_SystemStatus.dailyReleaseAmount;
            EEPROM_SaveTotalAmount(g_SystemStatus.totalReleaseAmount);
            
            g_SystemStatus.dailyReleaseAmount = 0;
        }
        
        g_SystemStatus.lastLogDay = currentTime.day;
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
    RTC_Configuration();
    
    GPIO_Configuration();
    
    SystemConfig_Init();
    
    g_SystemStatus.lastLogHour = 0xFF;
    g_SystemStatus.lastLogDay = 0xFF;
    g_SystemStatus.isNightMode = 0;
    g_SystemStatus.windowFault = WINDOW_FAULT_NONE;
    co2HistoryIndex = 0;
    firstSensorRead = 1;
    co2AtValveOpen = 0;
    g_PlantAbsorptionRate = 0.0f;
    g_PlantAbsorptionStartTime = 0;
    
    weatherTimer = 0;
    distributionTimer = 0;
    prechargeTimer = 0;
    fanTimer = 0;
    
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
    
    RTC_ValidateAndFix();
    
    Weather_Init();
    Precharge_Init();
    CO2_Distribution_Init();
    Fan_Control_Init();
    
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
        
        if (uwTick - rtcTimer >= TASK_RTC_INTERVAL)
        {
            rtcTimer = uwTick;
            Check_Hourly_Log();
        }
        
        if (uwTick - distributionTimer >= TASK_DISTRIBUTION_INTERVAL)
        {
            distributionTimer = uwTick;
            CO2_Distribution_UpdateFromMain(g_SystemStatus.co2Concentration);
            CO2_Distribution_Process();
        }
        
        if (uwTick - fanTimer >= TASK_FAN_INTERVAL)
        {
            fanTimer = uwTick;
            Fan_Control_EvaluateDistribution(&g_CO2_Distribution_Handle);
            Fan_Control_Process();
        }
        
        if (uwTick - prechargeTimer >= TASK_PRECHARGE_INTERVAL)
        {
            prechargeTimer = uwTick;
            Precharge_Process();
        }
        
        if (uwTick - weatherTimer >= TASK_WEATHER_INTERVAL)
        {
            weatherTimer = uwTick;
            if (Weather_IsDataValid())
            {
                Precharge_EvaluateSchedule(&g_Weather_Handle.forecast[0]);
            }
        }
    }
}

void RTC_IRQHandler(void)
{
    if (RTC_GetITStatus(RTC_IT_SEC) != RESET)
    {
        RTC_ClearITPendingBit(RTC_IT_SEC);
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
