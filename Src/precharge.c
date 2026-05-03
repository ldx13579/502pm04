#include "precharge.h"
#include "weather_api.h"
#include "config.h"
#include <string.h>
#include <stdio.h>

Precharge_Handle_t g_Precharge_Handle;
extern uint32_t uwTick;

void Precharge_Init(void)
{
    memset(&g_Precharge_Handle, 0, sizeof(Precharge_Handle_t));
    
    g_Precharge_Handle.enabled = 1;
    g_Precharge_Handle.autoSchedule = 1;
    g_Precharge_Handle.avoidPeakHours = 1;
    
    g_Precharge_Handle.state = PRECHARGE_STATE_IDLE;
    g_Precharge_Handle.scheduleValid = 0;
    
    g_Precharge_Handle.storage.currentPressure = 500;
    g_Precharge_Handle.storage.targetPressure = 800;
    g_Precharge_Handle.storage.capacityPercent = 50;
    g_Precharge_Handle.storage.isCharging = 0;
    
    g_Precharge_Handle.prechargeHourStart = 2;
    g_Precharge_Handle.prechargeHourEnd = 5;
}

void Precharge_Enable(void)
{
    g_Precharge_Handle.enabled = 1;
}

void Precharge_Disable(void)
{
    g_Precharge_Handle.enabled = 0;
}

void Precharge_Configure(uint8_t autoSchedule, uint8_t avoidPeakHours)
{
    g_Precharge_Handle.autoSchedule = autoSchedule;
    g_Precharge_Handle.avoidPeakHours = avoidPeakHours;
}

void Precharge_UpdateStorage(uint16_t pressure, uint8_t capacityPercent)
{
    if (pressure > PRECHARGE_STORAGE_MAX_PRESSURE)
    {
        pressure = PRECHARGE_STORAGE_MAX_PRESSURE;
    }
    
    g_Precharge_Handle.storage.currentPressure = pressure;
    g_Precharge_Handle.storage.capacityPercent = capacityPercent;
}

uint8_t Precharge_IsPeakHour(uint8_t hour)
{
    return (hour >= PRECHARGE_PEAK_HOUR_START && hour <= PRECHARGE_PEAK_HOUR_END) ? 1 : 0;
}

float Precharge_CalculateSuitability(Weather_Hourly_t* hourly, uint8_t hour)
{
    float suitability = 100.0f;
    
    if (g_Precharge_Handle.avoidPeakHours)
    {
        if (Precharge_IsPeakHour(hour))
        {
            suitability -= 50.0f;
        }
    }
    
    if (hourly != NULL)
    {
        if (hourly->estimatedLux > 50.0f)
        {
            suitability -= 20.0f;
        }
        else
        {
            suitability += 10.0f;
        }
        
        if (hourly->temperature > 25.0f)
        {
            suitability -= 10.0f;
        }
        else if (hourly->temperature < 15.0f)
        {
            suitability += 5.0f;
        }
        
        if (hourly->weatherType != WEATHER_SUNNY)
        {
            suitability += 5.0f;
        }
    }
    
    if (hour >= 22 || hour < 6)
    {
        suitability += 15.0f;
    }
    
    if (hour >= 2 && hour < 5)
    {
        suitability += 20.0f;
    }
    
    if (suitability < 0.0f)
    {
        suitability = 0.0f;
    }
    
    return suitability;
}

void Precharge_EvaluateHourSlots(Weather_Daily_t* forecast)
{
    uint8_t i;
    
    if (forecast == NULL)
    {
        for (i = 0; i < PRECHARGE_HOUR_COUNT; i++)
        {
            g_Precharge_Handle.hourSlots[i].hour = i;
            g_Precharge_Handle.hourSlots[i].estimatedLux = (i >= 6 && i < 19) ? 10000.0f : 0.0f;
            g_Precharge_Handle.hourSlots[i].estimatedTemp = (i >= 6 && i < 19) ? 25.0f : 15.0f;
            g_Precharge_Handle.hourSlots[i].isPeakHour = Precharge_IsPeakHour(i);
            g_Precharge_Handle.hourSlots[i].isPreferred = (i >= 2 && i < 5) ? 1 : 0;
            g_Precharge_Handle.hourSlots[i].suitabilityScore = Precharge_CalculateSuitability(NULL, i);
        }
        return;
    }
    
    for (i = 0; i < PRECHARGE_HOUR_COUNT; i++)
    {
        if (i < forecast->hourlyCount)
        {
            g_Precharge_Handle.hourSlots[i].hour = i;
            g_Precharge_Handle.hourSlots[i].estimatedLux = forecast->hourlyData[i].estimatedLux;
            g_Precharge_Handle.hourSlots[i].estimatedTemp = forecast->hourlyData[i].temperature;
            g_Precharge_Handle.hourSlots[i].isPeakHour = Precharge_IsPeakHour(i);
            g_Precharge_Handle.hourSlots[i].isPreferred = (i >= 2 && i < 5) ? 1 : 0;
            g_Precharge_Handle.hourSlots[i].suitabilityScore = 
                Precharge_CalculateSuitability(&forecast->hourlyData[i], i);
        }
        else
        {
            g_Precharge_Handle.hourSlots[i].hour = i;
            g_Precharge_Handle.hourSlots[i].estimatedLux = (i >= 6 && i < 19) ? 10000.0f : 0.0f;
            g_Precharge_Handle.hourSlots[i].estimatedTemp = (i >= 6 && i < 19) ? 25.0f : 15.0f;
            g_Precharge_Handle.hourSlots[i].isPeakHour = Precharge_IsPeakHour(i);
            g_Precharge_Handle.hourSlots[i].isPreferred = 0;
            g_Precharge_Handle.hourSlots[i].suitabilityScore = 50.0f;
        }
    }
}

float Precharge_EstimateCO2Need(Weather_Daily_t* forecast)
{
    float totalNeed = 0.0f;
    uint8_t i;
    
    if (forecast == NULL)
    {
        return 5000.0f;
    }
    
    for (i = 0; i < forecast->hourlyCount; i++)
    {
        if (forecast->hourlyData[i].estimatedLux > NIGHT_MODE_LIGHT_THRESHOLD)
        {
            totalNeed += 100.0f;
        }
    }
    
    return totalNeed;
}

uint16_t Precharge_CalculateStorageNeed(float co2Need)
{
    uint16_t pressure;
    
    pressure = (uint16_t)(co2Need / 5.0f);
    
    if (pressure < PRECHARGE_STORAGE_MIN_PRESSURE)
    {
        pressure = PRECHARGE_STORAGE_MIN_PRESSURE;
    }
    if (pressure > PRECHARGE_STORAGE_MAX_PRESSURE)
    {
        pressure = PRECHARGE_STORAGE_MAX_PRESSURE;
    }
    
    return pressure;
}

Precharge_Status_t Precharge_CalculateOptimalWindow(uint8_t* startHour, uint8_t* endHour)
{
    float bestScore = 0.0f;
    uint8_t bestStart = 0;
    uint8_t bestEnd = 0;
    uint8_t i, j;
    float consecutiveScore;
    uint8_t found = 0;
    
    if (startHour == NULL || endHour == NULL)
    {
        return PRECHARGE_ERROR;
    }
    
    for (i = 0; i < PRECHARGE_HOUR_COUNT; i++)
    {
        consecutiveScore = 0.0f;
        
        for (j = 0; j < PRECHARGE_MAX_DURATION && (i + j) < PRECHARGE_HOUR_COUNT; j++)
        {
            consecutiveScore += g_Precharge_Handle.hourSlots[i + j].suitabilityScore;
            
            if (j >= PRECHARGE_MIN_DURATION - 1)
            {
                float avgScore = consecutiveScore / (j + 1);
                
                if (avgScore > bestScore)
                {
                    bestScore = avgScore;
                    bestStart = i;
                    bestEnd = i + j;
                    found = 1;
                }
            }
        }
    }
    
    if (found)
    {
        *startHour = bestStart;
        *endHour = bestEnd;
        return PRECHARGE_OK;
    }
    
    *startHour = 2;
    *endHour = 5;
    return PRECHARGE_OK;
}

Precharge_Status_t Precharge_EvaluateSchedule(Weather_Daily_t* forecast)
{
    Precharge_Status_t status;
    uint8_t startHour, endHour;
    
    if (!g_Precharge_Handle.enabled)
    {
        return PRECHARGE_ERROR;
    }
    
    Precharge_EvaluateHourSlots(forecast);
    
    g_Precharge_Handle.estimatedNextDayCO2Need = Precharge_EstimateCO2Need(forecast);
    g_Precharge_Handle.estimatedStorageNeed = 
        Precharge_CalculateStorageNeed(g_Precharge_Handle.estimatedNextDayCO2Need);
    
    if (g_Precharge_Handle.storage.currentPressure >= g_Precharge_Handle.estimatedStorageNeed)
    {
        g_Precharge_Handle.state = PRECHARGE_STATE_COMPLETED;
        g_Precharge_Handle.scheduleValid = 0;
        return PRECHARGE_NOT_NEEDED;
    }
    
    status = Precharge_CalculateOptimalWindow(&startHour, &endHour);
    if (status != PRECHARGE_OK)
    {
        return status;
    }
    
    g_Precharge_Handle.schedule.startHour = startHour;
    g_Precharge_Handle.schedule.endHour = endHour;
    g_Precharge_Handle.schedule.durationHours = endHour - startHour + 1;
    g_Precharge_Handle.schedule.targetPressure = g_Precharge_Handle.estimatedStorageNeed;
    g_Precharge_Handle.schedule.targetCO2 = PRECHARGE_CO2_TARGET_PPM;
    g_Precharge_Handle.schedule.priority = PRECHARGE_PRIORITY_MEDIUM;
    g_Precharge_Handle.schedule.isActive = 0;
    g_Precharge_Handle.schedule.scheduledTime = uwTick;
    
    g_Precharge_Handle.state = PRECHARGE_STATE_SCHEDULED;
    g_Precharge_Handle.scheduleValid = 1;
    g_Precharge_Handle.lastScheduledTime = uwTick;
    
    return PRECHARGE_OK;
}

Precharge_Status_t Precharge_ScheduleOptimal(void)
{
    return Precharge_EvaluateSchedule(NULL);
}

Precharge_Status_t Precharge_StartCharging(uint16_t targetPressure, uint8_t durationHours)
{
    if (!g_Precharge_Handle.enabled)
    {
        return PRECHARGE_ERROR;
    }
    
    if (g_Precharge_Handle.storage.isCharging)
    {
        return PRECHARGE_OK;
    }
    
    if (g_Precharge_Handle.storage.currentPressure >= PRECHARGE_STORAGE_MAX_PRESSURE)
    {
        return PRECHARGE_STORAGE_FULL;
    }
    
    g_Precharge_Handle.storage.targetPressure = targetPressure;
    g_Precharge_Handle.storage.isCharging = 1;
    g_Precharge_Handle.storage.lastChargeTime = uwTick;
    
    g_Precharge_Handle.state = PRECHARGE_STATE_ACTIVE;
    
    return PRECHARGE_OK;
}

Precharge_Status_t Precharge_StopCharging(void)
{
    if (!g_Precharge_Handle.storage.isCharging)
    {
        return PRECHARGE_OK;
    }
    
    g_Precharge_Handle.storage.isCharging = 0;
    g_Precharge_Handle.state = PRECHARGE_STATE_COMPLETED;
    
    return PRECHARGE_OK;
}

Precharge_Status_t Precharge_CheckStorage(void)
{
    if (g_Precharge_Handle.storage.currentPressure < PRECHARGE_STORAGE_MIN_PRESSURE)
    {
        return PRECHARGE_STORAGE_LOW;
    }
    
    if (g_Precharge_Handle.storage.currentPressure >= PRECHARGE_STORAGE_MAX_PRESSURE)
    {
        return PRECHARGE_STORAGE_FULL;
    }
    
    return PRECHARGE_OK;
}

Precharge_Status_t Precharge_CheckScheduleTrigger(uint8_t currentHour)
{
    if (!g_Precharge_Handle.scheduleValid)
    {
        return PRECHARGE_ERROR;
    }
    
    if (g_Precharge_Handle.state != PRECHARGE_STATE_SCHEDULED)
    {
        return PRECHARGE_OK;
    }
    
    if (g_Precharge_Handle.avoidPeakHours && Precharge_IsPeakHour(currentHour))
    {
        return PRECHARGE_OUTSIDE_WINDOW;
    }
    
    if (currentHour >= g_Precharge_Handle.schedule.startHour && 
        currentHour <= g_Precharge_Handle.schedule.endHour)
    {
        Precharge_StartCharging(g_Precharge_Handle.schedule.targetPressure, 
                                  g_Precharge_Handle.schedule.durationHours);
        
        g_Precharge_Handle.schedule.isActive = 1;
        
        return PRECHARGE_OK;
    }
    
    return PRECHARGE_OUTSIDE_WINDOW;
}

void Precharge_Process(void)
{
    DateTime_t currentTime;
    
    if (!g_Precharge_Handle.enabled)
    {
        return;
    }
    
    RTC_GetDateTime(&currentTime);
    
    switch (g_Precharge_Handle.state)
    {
        case PRECHARGE_STATE_SCHEDULED:
            Precharge_CheckScheduleTrigger(currentTime.hour);
            break;
            
        case PRECHARGE_STATE_ACTIVE:
            if (g_Precharge_Handle.storage.isCharging)
            {
                if (g_Precharge_Handle.storage.currentPressure >= g_Precharge_Handle.storage.targetPressure)
                {
                    Precharge_StopCharging();
                }
                
                if (g_Precharge_Handle.schedule.isActive && 
                    currentTime.hour > g_Precharge_Handle.schedule.endHour)
                {
                    Precharge_StopCharging();
                }
            }
            break;
            
        case PRECHARGE_STATE_IDLE:
        case PRECHARGE_STATE_COMPLETED:
        case PRECHARGE_STATE_CANCELLED:
        case PRECHARGE_STATE_ERROR:
        default:
            break;
    }
}

uint8_t Precharge_IsScheduled(void)
{
    return (g_Precharge_Handle.state == PRECHARGE_STATE_SCHEDULED) ? 1 : 0;
}

uint8_t Precharge_IsCharging(void)
{
    return g_Precharge_Handle.storage.isCharging;
}

Precharge_State_t Precharge_GetState(void)
{
    return g_Precharge_Handle.state;
}

void Precharge_GenerateDemoSchedule(void)
{
    g_Precharge_Handle.schedule.startHour = 2;
    g_Precharge_Handle.schedule.endHour = 5;
    g_Precharge_Handle.schedule.durationHours = 4;
    g_Precharge_Handle.schedule.targetPressure = 800;
    g_Precharge_Handle.schedule.targetCO2 = 1200;
    g_Precharge_Handle.schedule.priority = PRECHARGE_PRIORITY_MEDIUM;
    g_Precharge_Handle.schedule.isActive = 0;
    
    g_Precharge_Handle.state = PRECHARGE_STATE_SCHEDULED;
    g_Precharge_Handle.scheduleValid = 1;
}

uint8_t Precharge_GetRemainingTime(uint8_t currentHour)
{
    if (g_Precharge_Handle.state != PRECHARGE_STATE_SCHEDULED)
    {
        return 0;
    }
    
    if (currentHour < g_Precharge_Handle.schedule.startHour)
    {
        return g_Precharge_Handle.schedule.startHour - currentHour;
    }
    
    return 0;
}

static Storage_Calculation_t g_lastStorageCalculation;

void GasState_Init(Gas_State_t* gasState)
{
    if (gasState == NULL)
    {
        return;
    }
    
    memset(gasState, 0, sizeof(Gas_State_t));
    gasState->compressibilityFactor = PRECHARGE_CO2_COMPRESSIBILITY;
}

float GasState_CalculateMoles_Ideal(float pressureKPa, float volumeCubicM, float temperatureK)
{
    float pressurePa;
    float moles;
    
    if (pressureKPa <= 0.0f || volumeCubicM <= 0.0f || temperatureK <= 0.0f)
    {
        return 0.0f;
    }
    
    pressurePa = pressureKPa * KPA_TO_PA;
    
    moles = (pressurePa * volumeCubicM) / (GAS_CONSTANT_R * temperatureK);
    
    return moles;
}

float GasState_CalculatePressure_Ideal(float moles, float volumeCubicM, float temperatureK)
{
    float pressurePa;
    float pressureKPa;
    
    if (moles <= 0.0f || volumeCubicM <= 0.0f || temperatureK <= 0.0f)
    {
        return 0.0f;
    }
    
    pressurePa = (moles * GAS_CONSTANT_R * temperatureK) / volumeCubicM;
    
    pressureKPa = pressurePa / KPA_TO_PA;
    
    return pressureKPa;
}

float GasState_CalculateMoles_Real(float pressureKPa, float volumeCubicM, float temperatureK, float compressibility)
{
    float idealMoles;
    float realMoles;
    
    if (compressibility <= 0.0f)
    {
        compressibility = 1.0f;
    }
    
    idealMoles = GasState_CalculateMoles_Ideal(pressureKPa, volumeCubicM, temperatureK);
    
    realMoles = idealMoles / compressibility;
    
    return realMoles;
}

float GasState_CalculatePressure_Real(float moles, float volumeCubicM, float temperatureK, float compressibility)
{
    float idealPressure;
    float realPressure;
    
    if (compressibility <= 0.0f)
    {
        compressibility = 1.0f;
    }
    
    idealPressure = GasState_CalculatePressure_Ideal(moles, volumeCubicM, temperatureK);
    
    realPressure = idealPressure * compressibility;
    
    return realPressure;
}

float GasState_MolesToGrams(float moles, float molarMass)
{
    if (molarMass <= 0.0f)
    {
        molarMass = CO2_MOLAR_MASS_G_PER_MOL;
    }
    
    return moles * molarMass;
}

float GasState_GramsToMoles(float grams, float molarMass)
{
    if (molarMass <= 0.0f || grams <= 0.0f)
    {
        return 0.0f;
    }
    
    molarMass = CO2_MOLAR_MASS_G_PER_MOL;
    
    return grams / molarMass;
}

float GasState_PPMToMoles(float ppm, float totalVolumeCubicM, float temperatureK)
{
    float molFraction;
    float totalMoles;
    float gasMoles;
    
    if (ppm <= 0.0f || totalVolumeCubicM <= 0.0f || temperatureK <= 0.0f)
    {
        return 0.0f;
    }
    
    molFraction = ppm * PPM_TO_MOL_RATIO;
    
    totalMoles = GasState_CalculateMoles_Ideal(STANDARD_PRESSURE_KPA, totalVolumeCubicM, temperatureK);
    
    gasMoles = totalMoles * molFraction;
    
    return gasMoles;
}

float GasState_MolesToPPM(float moles, float totalVolumeCubicM, float temperatureK)
{
    float totalMoles;
    float molFraction;
    float ppm;
    
    if (moles <= 0.0f || totalVolumeCubicM <= 0.0f || temperatureK <= 0.0f)
    {
        return 0.0f;
    }
    
    totalMoles = GasState_CalculateMoles_Ideal(STANDARD_PRESSURE_KPA, totalVolumeCubicM, temperatureK);
    
    if (totalMoles <= 0.0f)
    {
        return 0.0f;
    }
    
    molFraction = moles / totalMoles;
    
    ppm = molFraction / PPM_TO_MOL_RATIO;
    
    return ppm;
}

void Storage_CalculateFromPressure(Storage_Calculation_t* calc, 
                                     uint16_t currentPressureKPa,
                                     uint16_t targetPressureKPa,
                                     float storageVolumeLiters,
                                     float temperatureK)
{
    float volumeCubicM;
    float currentMoles, targetMoles, neededMoles;
    
    if (calc == NULL)
    {
        return;
    }
    
    memset(calc, 0, sizeof(Storage_Calculation_t));
    
    if (storageVolumeLiters <= 0.0f)
    {
        storageVolumeLiters = PRECHARGE_STORAGE_VOLUME_L;
    }
    
    if (temperatureK <= 0.0f)
    {
        temperatureK = ROOM_TEMPERATURE_K;
    }
    
    volumeCubicM = storageVolumeLiters * LITERS_TO_CUBIC_METERS;
    
    currentMoles = GasState_CalculateMoles_Real(
        (float)currentPressureKPa,
        volumeCubicM,
        temperatureK,
        PRECHARGE_CO2_COMPRESSIBILITY
    );
    
    targetMoles = GasState_CalculateMoles_Real(
        (float)targetPressureKPa,
        volumeCubicM,
        temperatureK,
        PRECHARGE_CO2_COMPRESSIBILITY
    );
    
    if (targetMoles > currentMoles)
    {
        neededMoles = targetMoles - currentMoles;
    }
    else
    {
        neededMoles = 0.0f;
    }
    
    calc->currentMassGrams = GasState_MolesToGrams(currentMoles, CO2_MOLAR_MASS_G_PER_MOL);
    calc->targetMassGrams = GasState_MolesToGrams(targetMoles, CO2_MOLAR_MASS_G_PER_MOL);
    calc->neededMassGrams = GasState_MolesToGrams(neededMoles, CO2_MOLAR_MASS_G_PER_MOL);
    
    calc->currentVolumeSTP = currentMoles * 22.4f;
    calc->targetVolumeSTP = targetMoles * 22.4f;
    
    calc->targetPressureKPa = targetPressureKPa;
    calc->isValid = 1;
}

uint16_t Storage_CalculatePressureFromNeed(float neededMassGrams,
                                             float currentMassGrams,
                                             float storageVolumeLiters,
                                             float temperatureK)
{
    float volumeCubicM;
    float currentMoles, neededMoles, targetMoles;
    float targetPressureKPa;
    
    if (storageVolumeLiters <= 0.0f)
    {
        storageVolumeLiters = PRECHARGE_STORAGE_VOLUME_L;
    }
    
    if (temperatureK <= 0.0f)
    {
        temperatureK = ROOM_TEMPERATURE_K;
    }
    
    volumeCubicM = storageVolumeLiters * LITERS_TO_CUBIC_METERS;
    
    currentMoles = GasState_GramsToMoles(currentMassGrams, CO2_MOLAR_MASS_G_PER_MOL);
    neededMoles = GasState_GramsToMoles(neededMassGrams, CO2_MOLAR_MASS_G_PER_MOL);
    
    targetMoles = currentMoles + neededMoles;
    
    targetPressureKPa = GasState_CalculatePressure_Real(
        targetMoles,
        volumeCubicM,
        temperatureK,
        PRECHARGE_CO2_COMPRESSIBILITY
    );
    
    if (targetPressureKPa > (float)PRECHARGE_STORAGE_MAX_PRESSURE)
    {
        targetPressureKPa = (float)PRECHARGE_STORAGE_MAX_PRESSURE;
    }
    
    if (targetPressureKPa < (float)PRECHARGE_STORAGE_MIN_PRESSURE)
    {
        targetPressureKPa = (float)PRECHARGE_STORAGE_MIN_PRESSURE;
    }
    
    return (uint16_t)(targetPressureKPa + 0.5f);
}

float Precharge_CalculateCO2MassFromPPM(float ppmDiff, float greenhouseVolumeCubicM)
{
    float moles;
    float massGrams;
    
    if (ppmDiff <= 0.0f || greenhouseVolumeCubicM <= 0.0f)
    {
        return 0.0f;
    }
    
    moles = GasState_PPMToMoles(ppmDiff, greenhouseVolumeCubicM, ROOM_TEMPERATURE_K);
    
    massGrams = GasState_MolesToGrams(moles, CO2_MOLAR_MASS_G_PER_MOL);
    
    return massGrams;
}

float Precharge_CalculatePPMDiffFromMass(float massGrams, float greenhouseVolumeCubicM)
{
    float moles;
    float ppm;
    
    if (massGrams <= 0.0f || greenhouseVolumeCubicM <= 0.0f)
    {
        return 0.0f;
    }
    
    moles = GasState_GramsToMoles(massGrams, CO2_MOLAR_MASS_G_PER_MOL);
    
    ppm = GasState_MolesToPPM(moles, greenhouseVolumeCubicM, ROOM_TEMPERATURE_K);
    
    return ppm;
}

Storage_Calculation_t* Precharge_GetLastCalculation(void)
{
    return &g_lastStorageCalculation;
}

uint16_t Precharge_CalculateStorageNeed_New(float co2NeedGrams)
{
    uint16_t currentPressure;
    float currentMass;
    float volumeCubicM;
    float currentMoles;
    
    currentPressure = g_Precharge_Handle.storage.currentPressure;
    
    volumeCubicM = PRECHARGE_STORAGE_VOLUME_L * LITERS_TO_CUBIC_METERS;
    
    currentMoles = GasState_CalculateMoles_Real(
        (float)currentPressure,
        volumeCubicM,
        ROOM_TEMPERATURE_K,
        PRECHARGE_CO2_COMPRESSIBILITY
    );
    
    currentMass = GasState_MolesToGrams(currentMoles, CO2_MOLAR_MASS_G_PER_MOL);
    
    return Storage_CalculatePressureFromNeed(
        co2NeedGrams,
        currentMass,
        PRECHARGE_STORAGE_VOLUME_L,
        ROOM_TEMPERATURE_K
    );
}

float Precharge_EstimateCO2Need_New(Weather_Daily_t* forecast)
{
    float totalPPMDiff = 0.0f;
    float totalMassGrams = 0.0f;
    uint8_t i;
    
    if (forecast == NULL)
    {
        totalPPMDiff = (PRECHARGE_CO2_TARGET_PPM - PRECHARGE_CO2_BASE_PPM) * 8.0f;
    }
    else
    {
        for (i = 0; i < forecast->hourlyCount; i++)
        {
            if (forecast->hourlyData[i].estimatedLux > NIGHT_MODE_LIGHT_THRESHOLD)
            {
                totalPPMDiff += (PRECHARGE_CO2_TARGET_PPM - PRECHARGE_CO2_BASE_PPM);
            }
        }
    }
    
    totalMassGrams = Precharge_CalculateCO2MassFromPPM(totalPPMDiff, GREENHOUSE_VOLUME_CUBIC_M);
    
    return totalMassGrams;
}
