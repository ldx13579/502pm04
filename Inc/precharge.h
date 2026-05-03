#ifndef __PRECHARGE_H
#define __PRECHARGE_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f10x.h"
#include "weather_api.h"
#include "config.h"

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

#define CO2_MOLAR_MASS_G_PER_MOL          44.01f
#define GAS_CONSTANT_R                    8.314f
#define PPM_TO_MOL_RATIO                  0.000001f
#define LITERS_TO_CUBIC_METERS            0.001f
#define KPA_TO_PA                         1000.0f

#define COMPRESSIBILITY_TABLE_SIZE        10
#define COMPRESSIBILITY_MAX_PRESSURE_KPA  10000.0f

typedef enum {
    COMPRESS_MODE_LOOKUP = 0,
    COMPRESS_MODE_POLYNOMIAL,
    COMPRESS_MODE_HYBRID
} Compress_Calc_Mode_t;

typedef struct {
    float pressureKPa;
    float compressibility;
    float temperatureK;
} Compressibility_Table_Entry_t;

typedef enum {
    GAS_STATE_IDEAL = 0,
    GAS_STATE_REAL
} Gas_State_Model_t;

typedef struct {
    float pressureKPa;
    float volumeCubicM;
    float temperatureK;
    float moles;
    float massGrams;
    float compressibilityFactor;
} Gas_State_t;

typedef struct {
    float currentMassGrams;
    float targetMassGrams;
    float neededMassGrams;
    float currentVolumeSTP;
    float targetVolumeSTP;
    uint16_t targetPressureKPa;
    uint8_t isValid;
} Storage_Calculation_t;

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

void GasState_Init(Gas_State_t* gasState);
float GasState_CalculateMoles_Ideal(float pressureKPa, float volumeCubicM, float temperatureK);
float GasState_CalculatePressure_Ideal(float moles, float volumeCubicM, float temperatureK);
float GasState_CalculateMoles_Real(float pressureKPa, float volumeCubicM, float temperatureK, float compressibility);
float GasState_CalculatePressure_Real(float moles, float volumeCubicM, float temperatureK, float compressibility);

float Compressibility_InitTable(void);
float Compressibility_GetFromLookup(float pressureKPa, float temperatureK);
float Compressibility_GetFromPolynomial(float pressureKPa, float temperatureK);
float Compressibility_Get(float pressureKPa, float temperatureK, Compress_Calc_Mode_t mode);

float GasState_CalculateMoles_Real_Dynamic(float pressureKPa, float volumeCubicM, float temperatureK);
float GasState_CalculatePressure_Real_Dynamic(float moles, float volumeCubicM, float temperatureK);
float Compressibility_GetCO2Default(float pressureKPa);

extern Compressibility_Table_Entry_t g_CO2_Compressibility_Table[COMPRESSIBILITY_TABLE_SIZE];
extern Compress_Calc_Mode_t g_Compressibility_Mode;

float GasState_MolesToGrams(float moles, float molarMass);
float GasState_GramsToMoles(float grams, float molarMass);

float GasState_PPMToMoles(float ppm, float totalVolumeCubicM, float temperatureK);
float GasState_MolesToPPM(float moles, float totalVolumeCubicM, float temperatureK);

void Storage_CalculateFromPressure(Storage_Calculation_t* calc, 
                                     uint16_t currentPressureKPa,
                                     uint16_t targetPressureKPa,
                                     float storageVolumeLiters,
                                     float temperatureK);

uint16_t Storage_CalculatePressureFromNeed(float neededMassGrams,
                                             float currentMassGrams,
                                             float storageVolumeLiters,
                                             float temperatureK);

float Precharge_CalculateCO2MassFromPPM(float ppmDiff, float greenhouseVolumeCubicM);
float Precharge_CalculatePPMDiffFromMass(float massGrams, float greenhouseVolumeCubicM);

Storage_Calculation_t* Precharge_GetLastCalculation(void);

#ifdef __cplusplus
}
#endif

#endif
