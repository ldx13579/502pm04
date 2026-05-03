#ifndef __CONFIG_H
#define __CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f10x.h"

#define FIRMWARE_VERSION        "V2.2.0"
#define FIRMWARE_DATE           "2026-05-03"

#define NIGHT_MODE_LIGHT_THRESHOLD     50.0f

#define IDW_POWER_PARAMETER             2.0f
#define IDW_MIN_DISTANCE                10.0f
#define IDW_MAX_SENSOR_COUNT            9

#define LEAKAGE_GRADIENT_BASE_THRESHOLD 50.0f
#define LEAKAGE_MAX_THRESHOLD           200.0f
#define VENTILATION_LOW_SPEED_THRESHOLD 30

#define GREENHOUSE_VOLUME_CUBIC_M       150.0f
#define GREENHOUSE_AIR_CHANGE_RATE_MIN  0.5f
#define GREENHOUSE_AIR_CHANGE_RATE_MAX  5.0f

#define PRECHARGE_STORAGE_VOLUME_L      50.0f
#define PRECHARGE_CO2_DENSITY_STP       1.977f
#define PRECHARGE_CO2_COMPRESSIBILITY   0.994f
#define STANDARD_PRESSURE_KPA           101.325f
#define STANDARD_TEMPERATURE_K          273.15f
#define ROOM_TEMPERATURE_K              298.15f

#define PWM_TIM_PRESCALER               71
#define PWM_TIM_PERIOD                  19999
#define PWM_DUTY_CYCLE_MIN              500
#define PWM_DUTY_CYCLE_MAX              2500
#define PWM_ANGLE_TO_DUTY_SCALE         11.111f
#define NIGHT_MODE_SUNSET_HOUR         18
#define NIGHT_MODE_SUNRISE_HOUR        6

#define RTC_MIN_VALID_YEAR              2020
#define RTC_MAX_VALID_YEAR              2050

#define CO2_PLANT_ABSORPTION_FACTOR     0.0005f
#define CO2_HISTORY_COUNT             10
#define WINDOW_MAX_MOVE_TIME_MS       15000
#define WINDOW_STALL_CURRENT_THRESHOLD  3000
#define WINDOW_STALL_CHECK_INTERVAL_MS  500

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

typedef enum {
    WINDOW_FAULT_NONE = 0,
    WINDOW_FAULT_STALL,
    WINDOW_FAULT_TIMEOUT,
    WINDOW_FAULT_UNKNOWN
} WindowFault_t;

typedef struct {
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
    uint8_t day;
    uint8_t month;
    uint16_t year;
    uint8_t weekDay;
} DateTime_t;

typedef struct {
    uint16_t co2Value;
    uint32_t timestamp;
} CO2History_t;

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
    
    float greenhouseVolumeCubicM;
    float storageVolumeLiters;
    uint8_t fanCount;
    uint8_t sensorCount;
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
    
    DateTime_t currentTime;
    uint8_t lastLogHour;
    uint8_t lastLogDay;
    
    WindowFault_t windowFault;
    uint8_t windowFaultCode;
    
    CO2History_t co2History[CO2_HISTORY_COUNT];
    uint8_t co2HistoryIndex;
    float co2RateOfChange;
    uint32_t actualReleaseAmount;
    
    uint8_t isNightMode;
    uint32_t valveValidOpenTime;
    uint32_t valveLastValidCloseTime;
} SystemStatus_t;

extern SystemConfig_t g_SystemConfig;
extern SystemStatus_t g_SystemStatus;

void SystemConfig_Init(void);

#ifdef __cplusplus
}
#endif

#endif
