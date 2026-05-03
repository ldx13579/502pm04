#ifndef __CONFIG_H
#define __CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f10x.h"

#define FIRMWARE_VERSION        "V1.0.0"
#define FIRMWARE_DATE           "2024-05-02"

typedef enum {
    CROP_TOMATO = 0,
    CROP_CUCUMBER,
    CROP_PEPPER,
    CROP_LETTUCE,
    CROP_MAX
} CropType_t;

typedef enum {
    WINDOW_FULL_CLOSED = 0,
    WINDOW_25_OPEN,
    WINDOW_50_OPEN,
    WINDOW_75_OPEN,
    WINDOW_FULL_OPEN
} WindowPosition_t;

typedef struct {
    CropType_t cropType;
    float lai;
    uint16_t targetTempMin;
    uint16_t targetTempMax;
    uint8_t targetHumidityMin;
    uint8_t targetHumidityMax;
    uint16_t co2BaseTarget;
    uint16_t tempThresholdHigh;
    uint16_t tempThresholdLow;
    uint8_t humidityThresholdHigh;
    uint16_t valveDelay;
} SystemConfig_t;

typedef struct {
    float lightLux;
    float temperature;
    float humidity;
    uint16_t co2Concentration;
    uint16_t co2Target;
    uint32_t dailyReleaseAmount;
    uint32_t totalReleaseAmount;
    float efficiency;
    uint8_t isValveOpen;
    WindowPosition_t windowPos;
    uint8_t systemMode;
    uint16_t co2LastHour;
    uint32_t lastUpdateTime;
} SystemStatus_t;

extern SystemConfig_t g_SystemConfig;
extern SystemStatus_t g_SystemStatus;

void SystemConfig_Init(void);

#ifdef __cplusplus
}
#endif

#endif
