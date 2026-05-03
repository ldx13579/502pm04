#include "config.h"

SystemConfig_t g_SystemConfig;
SystemStatus_t g_SystemStatus;

void SystemConfig_Init(void)
{
    g_SystemConfig.cropType = CROP_TOMATO;
    g_SystemConfig.lai = 3.0f;
    g_SystemConfig.targetTempMin = 150;
    g_SystemConfig.targetTempMax = 280;
    g_SystemConfig.targetHumidityMin = 50;
    g_SystemConfig.targetHumidityMax = 85;
    g_SystemConfig.co2BaseTarget = 800;
    g_SystemConfig.tempThresholdHigh = 320;
    g_SystemConfig.tempThresholdLow = 280;
    g_SystemConfig.humidityThresholdHigh = 90;
    g_SystemConfig.valveDelay = 500;
    
    g_SystemStatus.lightLux = 0.0f;
    g_SystemStatus.temperature = 25.0f;
    g_SystemStatus.humidity = 60.0f;
    g_SystemStatus.co2Concentration = 400;
    g_SystemStatus.co2Target = 800;
    g_SystemStatus.dailyReleaseAmount = 0;
    g_SystemStatus.totalReleaseAmount = 0;
    g_SystemStatus.efficiency = 100.0f;
    g_SystemStatus.isValveOpen = 0;
    g_SystemStatus.windowPos = WINDOW_FULL_CLOSED;
    g_SystemStatus.systemMode = 1;
    g_SystemStatus.co2LastHour = 400;
    g_SystemStatus.lastUpdateTime = 0;
}
