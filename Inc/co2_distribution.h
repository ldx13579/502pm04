#ifndef __CO2_DISTRIBUTION_H
#define __CO2_DISTRIBUTION_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f10x.h"

#define CO2_SENSOR_COUNT           3
#define CO2_SENSOR_MAX_LOCATIONS   9
#define CO2_HISTORY_SIZE           10
#define CO2_LEAKAGE_THRESHOLD_PPM  200
#define CO2_DISTRIBUTION_THRESHOLD 150

typedef enum {
    CO2_SENSOR_OK = 0,
    CO2_SENSOR_ERROR,
    CO2_SENSOR_TIMEOUT,
    CO2_SENSOR_NO_DATA
} CO2_Sensor_Status_t;

typedef enum {
    LEAKAGE_NONE = 0,
    LEAKAGE_LOW,
    LEAKAGE_MEDIUM,
    LEAKAGE_HIGH,
    LEAKAGE_CRITICAL
} Leakage_Level_t;

typedef enum {
    LOCATION_NW = 0,
    LOCATION_N,
    LOCATION_NE,
    LOCATION_W,
    LOCATION_CENTER,
    LOCATION_E,
    LOCATION_SW,
    LOCATION_S,
    LOCATION_SE
} Sensor_Location_t;

typedef struct {
    uint16_t co2Value;
    uint32_t timestamp;
    uint8_t valid;
} CO2_SensorHistory_t;

typedef struct {
    uint8_t id;
    Sensor_Location_t location;
    uint16_t xPos;
    uint16_t yPos;
    
    uint16_t currentCO2;
    uint16_t lastCO2;
    uint16_t minCO2;
    uint16_t maxCO2;
    
    CO2_SensorHistory_t history[CO2_HISTORY_SIZE];
    uint8_t historyIndex;
    
    CO2_Sensor_Status_t status;
    uint8_t enabled;
    uint32_t lastReadTime;
} CO2_DiffusionSensor_t;

typedef struct {
    uint16_t co2Value;
    Sensor_Location_t location;
    uint8_t row;
    uint8_t col;
} CO2_HeatmapCell_t;

typedef struct {
    uint16_t gridSize;
    CO2_HeatmapCell_t cells[CO2_SENSOR_MAX_LOCATIONS];
    uint16_t minValue;
    uint16_t maxValue;
    uint16_t avgValue;
    uint32_t updateTime;
} CO2_Heatmap_t;

typedef struct {
    Leakage_Level_t level;
    Sensor_Location_t location;
    uint16_t detectedCO2;
    int16_t gradient;
    uint32_t detectedTime;
    uint8_t confirmed;
    uint8_t falseAlarmCount;
} Leakage_Detected_t;

typedef struct {
    uint16_t currentSensor;
    
    CO2_DiffusionSensor_t sensors[CO2_SENSOR_COUNT];
    
    CO2_Heatmap_t heatmap;
    
    Leakage_Detected_t detectedLeaks[5];
    uint8_t leakCount;
    
    uint16_t referenceCO2;
    uint16_t distributionVariance;
    uint8_t distributionUniform;
    
    uint8_t enabled;
    uint8_t autoAdjustFan;
    uint32_t lastUpdateTime;
    uint32_t lastLeakCheckTime;
} CO2_Distribution_Handle_t;

extern CO2_Distribution_Handle_t g_CO2_Distribution_Handle;

void CO2_Distribution_Init(void);
void CO2_Distribution_Enable(void);
void CO2_Distribution_Disable(void);
void CO2_Distribution_Configure(uint8_t autoAdjustFan);

void CO2_Distribution_SetSensorLocation(uint8_t sensorId, Sensor_Location_t location,
                                           uint16_t xPos, uint16_t yPos);
void CO2_Distribution_EnableSensor(uint8_t sensorId);
void CO2_Distribution_DisableSensor(uint8_t sensorId);

CO2_Sensor_Status_t CO2_Distribution_ReadSensor(uint8_t sensorId, uint16_t* co2Value);
CO2_Sensor_Status_t CO2_Distribution_ReadAllSensors(void);
CO2_Sensor_Status_t CO2_Distribution_ReadReference(uint16_t* co2Value);

void CO2_Distribution_UpdateFromMain(uint16_t mainCO2);
void CO2_Distribution_GenerateDistribution(void);

void CO2_Heatmap_Init(CO2_Heatmap_t* heatmap);
void CO2_Heatmap_Update(CO2_Heatmap_t* heatmap, CO2_DiffusionSensor_t* sensors, uint8_t count);
void CO2_Heatmap_Interpolate(CO2_Heatmap_t* heatmap);
uint16_t CO2_Heatmap_GetValueAt(CO2_Heatmap_t* heatmap, uint8_t row, uint8_t col);
uint8_t CO2_Heatmap_GetColorIndex(uint16_t value, uint16_t minVal, uint16_t maxVal);

float IDW_CalculateDistance(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2);
float IDW_CalculateWeight(float distance, float powerParam);
float IDW_CalculateDynamicPowerParam(uint8_t validSensorCount, float avgDistance);
uint16_t IDW_InterpolatePoint(uint16_t targetX, uint16_t targetY,
                                CO2_DiffusionSensor_t* sensors, uint8_t sensorCount);
uint16_t IDW_InterpolatePoint_Dynamic(uint16_t targetX, uint16_t targetY,
                                        CO2_DiffusionSensor_t* sensors, uint8_t sensorCount);
void CO2_Heatmap_InterpolateIDW(CO2_Heatmap_t* heatmap, CO2_DiffusionSensor_t* sensors, uint8_t count);
void CO2_Heatmap_InterpolateIDW_Dynamic(CO2_Heatmap_t* heatmap, CO2_DiffusionSensor_t* sensors, uint8_t count);

uint8_t Leakage_Detect(void);
uint8_t Leakage_DetectByGradient(void);
uint8_t Leakage_DetectByDistribution(void);
Leakage_Level_t Leakage_EvaluateLevel(uint16_t co2Diff, int16_t gradient);
float Leakage_CalculateDynamicThreshold(uint8_t ventilationSpeed, float greenhouseVolume);
uint8_t Leakage_DetectDynamic(float rate, uint8_t ventilationSpeed);
void Leakage_SetVentilationSpeed(uint8_t speed);
void Leakage_Clear(void);
void Leakage_Confirm(uint8_t leakIndex);
void Leakage_FalseAlarm(uint8_t leakIndex);

void CO2_Distribution_AnalyzeDistribution(void);
float CO2_Distribution_CalculateVariance(void);
uint16_t CO2_Distribution_GetMaxDiff(void);
uint16_t CO2_Distribution_GetMin(void);
uint16_t CO2_Distribution_GetMax(void);
uint16_t CO2_Distribution_GetAverage(void);

uint8_t CO2_Distribution_FindDeadZone(Sensor_Location_t* location);
uint8_t CO2_Distribution_NeedFanAdjustment(int16_t* targetAngle);
void CO2_Distribution_SuggestFanAdjustment(void);

void CO2_Distribution_Process(void);
void CO2_Distribution_AddHistory(uint8_t sensorId, uint16_t co2Value);
float CO2_Distribution_GetRateOfChange(uint8_t sensorId);

uint8_t CO2_Distribution_IsEnabled(void);
uint8_t CO2_Distribution_ValidSensorCount(void);
uint32_t CO2_Distribution_GetLastUpdateTime(void);

#ifdef __cplusplus
}
#endif

#endif
