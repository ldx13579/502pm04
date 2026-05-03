#ifndef __PRECHARGE_H
#define __PRECHARGE_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f10x.h"
#include "weather_api.h"

#define PRECHARGE_STORAGE_MAX_PRESSURE    1000
#define PRECHARGE_STORAGE_MIN_PRESSURE    100
#define PRECHARGE_STORAGE_DEFAULT_LEVEL    70

#define PRECHARGE_CO2_TARGET_PPM          1200
#define PRECHARGE_CO2_BASE_PPM            400

#define PRECHARGE_HOUR_COUNT              24
#define PRECHARGE_MIN_DURATION            1
#define PRECHARGE_MAX_DURATION            4

#define PRECHARGE_PEAK_HOUR_START         8
#define PRECHARGE_PEAK_HOUR_END           22

typedef enum {
    PRECHARGE_OK = 0,
    PRECHARGE_ERROR,
    PRECHARGE_NOT_NEEDED,
    PRECHARGE_OUTSIDE_WINDOW,
    PRECHARGE_STORAGE_FULL,
    PRECHARGE_STORAGE_LOW
} Precharge_Status_t;

typedef enum {
    PRECHARGE_STATE_IDLE = 0,
    PRECHARGE_STATE_SCHEDULED,
    PRECHARGE_STATE_ACTIVE,
    PRECHARGE_STATE_COMPLETED,
    PRECHARGE_STATE_CANCELLED,
    PRECHARGE_STATE_ERROR
} Precharge_State_t;

typedef enum {
    PRECHARGE_PRIORITY_LOW = 0,
    PRECHARGE_PRIORITY_MEDIUM,
    PRECHARGE_PRIORITY_HIGH,
    PRECHARGE_PRIORITY_CRITICAL
} Precharge_Priority_t;

typedef struct {
    uint8_t hour;
    float estimatedLux;
    float estimatedTemp;
    uint8_t isPeakHour;
    uint8_t isPreferred;
    float suitabilityScore;
} Precharge_HourSlot_t;

typedef struct {
    uint8_t startHour;
    uint8_t endHour;
    uint8_t durationHours;
    uint16_t targetPressure;
    uint16_t targetCO2;
    Precharge_Priority_t priority;
    uint8_t isActive;
    uint32_t scheduledTime;
} Precharge_Schedule_t;

typedef struct {
    uint16_t currentPressure;
    uint16_t targetPressure;
    uint8_t capacityPercent;
    uint8_t isCharging;
    uint32_t lastChargeTime;
} Precharge_Storage_t;

typedef struct {
    uint8_t enabled;
    uint8_t autoSchedule;
    uint8_t avoidPeakHours;
    
    Precharge_State_t state;
    Precharge_Storage_t storage;
    Precharge_Schedule_t schedule;
    Precharge_HourSlot_t hourSlots[PRECHARGE_HOUR_COUNT];
    
    uint8_t prechargeHourStart;
    uint8_t prechargeHourEnd;
    
    float estimatedNextDayCO2Need;
    uint16_t estimatedStorageNeed;
    
    uint32_t lastScheduledTime;
    uint32_t lastEvalTime;
    uint8_t scheduleValid;
} Precharge_Handle_t;

extern Precharge_Handle_t g_Precharge_Handle;

void Precharge_Init(void);
void Precharge_Enable(void);
void Precharge_Disable(void);
void Precharge_Configure(uint8_t autoSchedule, uint8_t avoidPeakHours);

void Precharge_UpdateStorage(uint16_t pressure, uint8_t capacityPercent);
Precharge_Status_t Precharge_StartCharging(uint16_t targetPressure, uint8_t durationHours);
Precharge_Status_t Precharge_StopCharging(void);
Precharge_Status_t Precharge_CheckStorage(void);

Precharge_Status_t Precharge_EvaluateSchedule(Weather_Daily_t* forecast);
Precharge_Status_t Precharge_ScheduleOptimal(void);
Precharge_Status_t Precharge_CalculateOptimalWindow(uint8_t* startHour, uint8_t* endHour);

float Precharge_EstimateCO2Need(Weather_Daily_t* forecast);
uint16_t Precharge_CalculateStorageNeed(float co2Need);

uint8_t Precharge_IsScheduled(void);
uint8_t Precharge_IsCharging(void);
uint8_t Precharge_IsPeakHour(uint8_t hour);
Precharge_State_t Precharge_GetState(void);

void Precharge_EvaluateHourSlots(Weather_Daily_t* forecast);
float Precharge_CalculateSuitability(Weather_Hourly_t* hourly, uint8_t hour);
void Precharge_SortSlotsBySuitability(Precharge_HourSlot_t* slots, uint8_t count);

Precharge_Status_t Precharge_CheckScheduleTrigger(uint8_t currentHour);
void Precharge_Process(void);

void Precharge_GenerateDemoSchedule(void);
uint8_t Precharge_GetRemainingTime(uint8_t currentHour);

#ifdef __cplusplus
}
#endif

#endif
