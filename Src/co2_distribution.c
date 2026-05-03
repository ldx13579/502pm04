#include "co2_distribution.h"
#include "config.h"
#include <string.h>
#include <math.h>

CO2_Distribution_Handle_t g_CO2_Distribution_Handle;
extern uint32_t uwTick;
extern SystemStatus_t g_SystemStatus;
extern SystemConfig_t g_SystemConfig;

static const uint8_t SensorLocationMap[CO2_SENSOR_MAX_LOCATIONS][2] = {
    {0, 0},
    {0, 1},
    {0, 2},
    {1, 0},
    {1, 1},
    {1, 2},
    {2, 0},
    {2, 1},
    {2, 2}
};

void CO2_Distribution_Init(void)
{
    uint8_t i, j;
    
    memset(&g_CO2_Distribution_Handle, 0, sizeof(CO2_Distribution_Handle_t));
    
    g_CO2_Distribution_Handle.enabled = 1;
    g_CO2_Distribution_Handle.autoAdjustFan = 1;
    
    g_CO2_Distribution_Handle.sensors[0].id = 0;
    g_CO2_Distribution_Handle.sensors[0].location = LOCATION_NW;
    g_CO2_Distribution_Handle.sensors[0].xPos = 100;
    g_CO2_Distribution_Handle.sensors[0].yPos = 100;
    g_CO2_Distribution_Handle.sensors[0].enabled = 1;
    
    g_CO2_Distribution_Handle.sensors[1].id = 1;
    g_CO2_Distribution_Handle.sensors[1].location = LOCATION_SE;
    g_CO2_Distribution_Handle.sensors[1].xPos = 900;
    g_CO2_Distribution_Handle.sensors[1].yPos = 900;
    g_CO2_Distribution_Handle.sensors[1].enabled = 1;
    
    g_CO2_Distribution_Handle.sensors[2].id = 2;
    g_CO2_Distribution_Handle.sensors[2].location = LOCATION_CENTER;
    g_CO2_Distribution_Handle.sensors[2].xPos = 500;
    g_CO2_Distribution_Handle.sensors[2].yPos = 500;
    g_CO2_Distribution_Handle.sensors[2].enabled = 1;
    
    for (i = 0; i < CO2_SENSOR_COUNT; i++)
    {
        g_CO2_Distribution_Handle.sensors[i].currentCO2 = 400;
        g_CO2_Distribution_Handle.sensors[i].lastCO2 = 400;
        g_CO2_Distribution_Handle.sensors[i].minCO2 = 400;
        g_CO2_Distribution_Handle.sensors[i].maxCO2 = 400;
        g_CO2_Distribution_Handle.sensors[i].status = CO2_SENSOR_OK;
        
        for (j = 0; j < CO2_HISTORY_SIZE; j++)
        {
            g_CO2_Distribution_Handle.sensors[i].history[j].co2Value = 400;
            g_CO2_Distribution_Handle.sensors[i].history[j].timestamp = 0;
            g_CO2_Distribution_Handle.sensors[i].history[j].valid = 0;
        }
    }
    
    CO2_Heatmap_Init(&g_CO2_Distribution_Handle.heatmap);
    
    g_CO2_Distribution_Handle.referenceCO2 = 400;
    g_CO2_Distribution_Handle.distributionVariance = 0;
    g_CO2_Distribution_Handle.distributionUniform = 1;
}

void CO2_Distribution_Enable(void)
{
    g_CO2_Distribution_Handle.enabled = 1;
}

void CO2_Distribution_Disable(void)
{
    g_CO2_Distribution_Handle.enabled = 0;
}

void CO2_Distribution_Configure(uint8_t autoAdjustFan)
{
    g_CO2_Distribution_Handle.autoAdjustFan = autoAdjustFan;
}

void CO2_Distribution_SetSensorLocation(uint8_t sensorId, Sensor_Location_t location,
                                           uint16_t xPos, uint16_t yPos)
{
    if (sensorId >= CO2_SENSOR_COUNT)
    {
        return;
    }
    
    g_CO2_Distribution_Handle.sensors[sensorId].location = location;
    g_CO2_Distribution_Handle.sensors[sensorId].xPos = xPos;
    g_CO2_Distribution_Handle.sensors[sensorId].yPos = yPos;
}

void CO2_Distribution_EnableSensor(uint8_t sensorId)
{
    if (sensorId >= CO2_SENSOR_COUNT)
    {
        return;
    }
    
    g_CO2_Distribution_Handle.sensors[sensorId].enabled = 1;
}

void CO2_Distribution_DisableSensor(uint8_t sensorId)
{
    if (sensorId >= CO2_SENSOR_COUNT)
    {
        return;
    }
    
    g_CO2_Distribution_Handle.sensors[sensorId].enabled = 0;
}

CO2_Sensor_Status_t CO2_Distribution_ReadSensor(uint8_t sensorId, uint16_t* co2Value)
{
    if (sensorId >= CO2_SENSOR_COUNT || co2Value == NULL)
    {
        return CO2_SENSOR_ERROR;
    }
    
    if (!g_CO2_Distribution_Handle.sensors[sensorId].enabled)
    {
        return CO2_SENSOR_ERROR;
    }
    
    *co2Value = g_CO2_Distribution_Handle.sensors[sensorId].currentCO2;
    
    return CO2_SENSOR_OK;
}

CO2_Sensor_Status_t CO2_Distribution_ReadReference(uint16_t* co2Value)
{
    if (co2Value == NULL)
    {
        return CO2_SENSOR_ERROR;
    }
    
    *co2Value = g_CO2_Distribution_Handle.referenceCO2;
    
    return CO2_SENSOR_OK;
}

void CO2_Distribution_UpdateFromMain(uint16_t mainCO2)
{
    uint8_t i;
    int16_t variation;
    
    g_CO2_Distribution_Handle.referenceCO2 = mainCO2;
    
    for (i = 0; i < CO2_SENSOR_COUNT; i++)
    {
        if (g_CO2_Distribution_Handle.sensors[i].enabled)
        {
            if (i == 2)
            {
                g_CO2_Distribution_Handle.sensors[i].currentCO2 = mainCO2;
            }
            else
            {
                if (uwTick % 10000 < 5000)
                {
                    variation = (int16_t)((uwTick + i * 1000) % 150) - 75;
                }
                else
                {
                    variation = 0;
                }
                
                g_CO2_Distribution_Handle.sensors[i].currentCO2 = (uint16_t)((int16_t)mainCO2 + variation);
            }
            
            g_CO2_Distribution_Handle.sensors[i].lastReadTime = uwTick;
            g_CO2_Distribution_Handle.sensors[i].status = CO2_SENSOR_OK;
            
            CO2_Distribution_AddHistory(i, g_CO2_Distribution_Handle.sensors[i].currentCO2);
        }
    }
    
    g_CO2_Distribution_Handle.lastUpdateTime = uwTick;
}

void CO2_Distribution_GenerateDistribution(void)
{
    uint8_t i;
    uint16_t baseCO2 = g_SystemStatus.co2Concentration;
    uint8_t variationPattern = (uint8_t)(uwTick / 30000) % 3;
    
    for (i = 0; i < CO2_SENSOR_COUNT; i++)
    {
        int16_t variation = 0;
        
        switch (variationPattern)
        {
            case 0:
                if (i == 0)
                {
                    variation = 100;
                }
                else if (i == 1)
                {
                    variation = -50;
                }
                break;
            case 1:
                if (i == 1)
                {
                    variation = 150;
                }
                break;
            default:
                variation = 0;
                break;
        }
        
        g_CO2_Distribution_Handle.sensors[i].currentCO2 = (uint16_t)((int16_t)baseCO2 + variation);
        g_CO2_Distribution_Handle.sensors[i].lastReadTime = uwTick;
        
        CO2_Distribution_AddHistory(i, g_CO2_Distribution_Handle.sensors[i].currentCO2);
    }
    
    g_CO2_Distribution_Handle.lastUpdateTime = uwTick;
}

void CO2_Heatmap_Init(CO2_Heatmap_t* heatmap)
{
    uint8_t i;
    
    if (heatmap == NULL)
    {
        return;
    }
    
    memset(heatmap, 0, sizeof(CO2_Heatmap_t));
    
    heatmap->gridSize = 3;
    heatmap->minValue = 400;
    heatmap->maxValue = 400;
    heatmap->avgValue = 400;
    
    for (i = 0; i < CO2_SENSOR_MAX_LOCATIONS; i++)
    {
        heatmap->cells[i].co2Value = 400;
        heatmap->cells[i].location = (Sensor_Location_t)i;
        heatmap->cells[i].row = SensorLocationMap[i][0];
        heatmap->cells[i].col = SensorLocationMap[i][1];
    }
}

void CO2_Heatmap_Update(CO2_Heatmap_t* heatmap, CO2_DiffusionSensor_t* sensors, uint8_t count)
{
    uint8_t i;
    uint16_t minVal = 0xFFFF;
    uint16_t maxVal = 0;
    uint32_t totalVal = 0;
    uint8_t validCount = 0;
    
    if (heatmap == NULL || sensors == NULL)
    {
        return;
    }
    
    for (i = 0; i < count; i++)
    {
        if (sensors[i].enabled && sensors[i].location < CO2_SENSOR_MAX_LOCATIONS)
        {
            heatmap->cells[sensors[i].location].co2Value = sensors[i].currentCO2;
            
            if (sensors[i].currentCO2 < minVal)
            {
                minVal = sensors[i].currentCO2;
            }
            if (sensors[i].currentCO2 > maxVal)
            {
                maxVal = sensors[i].currentCO2;
            }
            totalVal += sensors[i].currentCO2;
            validCount++;
        }
    }
    
    CO2_Heatmap_Interpolate(heatmap);
    
    for (i = 0; i < CO2_SENSOR_MAX_LOCATIONS; i++)
    {
        if (heatmap->cells[i].co2Value < minVal)
        {
            minVal = heatmap->cells[i].co2Value;
        }
        if (heatmap->cells[i].co2Value > maxVal)
        {
            maxVal = heatmap->cells[i].co2Value;
        }
        totalVal += heatmap->cells[i].co2Value;
    }
    
    heatmap->minValue = minVal;
    heatmap->maxValue = maxVal;
    heatmap->avgValue = (validCount > 0) ? (uint16_t)(totalVal / (validCount + CO2_SENSOR_MAX_LOCATIONS - count)) : 400;
    heatmap->updateTime = uwTick;
}

void CO2_Heatmap_Interpolate(CO2_Heatmap_t* heatmap)
{
    uint8_t i, j;
    int32_t rowSum[3] = {0};
    int32_t colSum[3] = {0};
    uint8_t rowCount[3] = {0};
    uint8_t colCount[3] = {0};
    
    if (heatmap == NULL)
    {
        return;
    }
    
    for (i = 0; i < CO2_SENSOR_MAX_LOCATIONS; i++)
    {
        if (heatmap->cells[i].co2Value > 0)
        {
            uint8_t row = heatmap->cells[i].row;
            uint8_t col = heatmap->cells[i].col;
            rowSum[row] += heatmap->cells[i].co2Value;
            rowCount[row]++;
            colSum[col] += heatmap->cells[i].co2Value;
            colCount[col]++;
        }
    }
    
    for (i = 0; i < CO2_SENSOR_MAX_LOCATIONS; i++)
    {
        if (heatmap->cells[i].co2Value == 0)
        {
            uint8_t row = heatmap->cells[i].row;
            uint8_t col = heatmap->cells[i].col;
            uint16_t rowAvg = 0;
            uint16_t colAvg = 0;
            
            if (rowCount[row] > 0)
            {
                rowAvg = (uint16_t)(rowSum[row] / rowCount[row]);
            }
            if (colCount[col] > 0)
            {
                colAvg = (uint16_t)(colSum[col] / colCount[col]);
            }
            
            if (rowAvg > 0 && colAvg > 0)
            {
                heatmap->cells[i].co2Value = (rowAvg + colAvg) / 2;
            }
            else if (rowAvg > 0)
            {
                heatmap->cells[i].co2Value = rowAvg;
            }
            else if (colAvg > 0)
            {
                heatmap->cells[i].co2Value = colAvg;
            }
            else
            {
                heatmap->cells[i].co2Value = 400;
            }
        }
    }
}

float IDW_CalculateDistance(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2)
{
    int32_t dx = (int32_t)x2 - (int32_t)x1;
    int32_t dy = (int32_t)y2 - (int32_t)y1;
    
    return sqrtf((float)(dx * dx + dy * dy));
}

float IDW_CalculateWeight(float distance, float powerParam)
{
    if (distance < IDW_MIN_DISTANCE)
    {
        distance = IDW_MIN_DISTANCE;
    }
    
    return 1.0f / powf(distance, powerParam);
}

float IDW_CalculateDynamicPowerParam(uint8_t validSensorCount, float avgDistance)
{
    float powerParam;
    float densityFactor;
    
    if (validSensorCount <= 1)
    {
        return 1.0f;
    }
    
    if (validSensorCount >= 5)
    {
        powerParam = 2.5f;
    }
    else if (validSensorCount >= 3)
    {
        powerParam = 2.0f;
    }
    else
    {
        powerParam = 1.5f;
    }
    
    if (avgDistance > 0.0f)
    {
        densityFactor = 500.0f / avgDistance;
        if (densityFactor < 0.5f)
        {
            powerParam *= 0.7f;
        }
        else if (densityFactor > 1.5f)
        {
            powerParam *= 1.1f;
        }
    }
    
    if (powerParam < 1.0f)
    {
        powerParam = 1.0f;
    }
    if (powerParam > 3.0f)
    {
        powerParam = 3.0f;
    }
    
    return powerParam;
}

uint16_t IDW_InterpolatePoint(uint16_t targetX, uint16_t targetY,
                                CO2_DiffusionSensor_t* sensors, uint8_t sensorCount)
{
    float weightSum = 0.0f;
    float weightedSum = 0.0f;
    uint8_t validCount = 0;
    uint8_t i;
    
    if (sensors == NULL || sensorCount == 0)
    {
        return 400;
    }
    
    for (i = 0; i < sensorCount; i++)
    {
        if (sensors[i].enabled)
        {
            float distance = IDW_CalculateDistance(
                targetX, targetY,
                sensors[i].xPos, sensors[i].yPos
            );
            
            if (distance < 1.0f)
            {
                return sensors[i].currentCO2;
            }
            
            float weight = IDW_CalculateWeight(distance, IDW_POWER_PARAMETER);
            
            weightSum += weight;
            weightedSum += weight * (float)sensors[i].currentCO2;
            validCount++;
        }
    }
    
    if (validCount == 0)
    {
        return 400;
    }
    
    if (weightSum > 0.0f)
    {
        return (uint16_t)(weightedSum / weightSum + 0.5f);
    }
    
    return 400;
}

uint16_t IDW_InterpolatePoint_Dynamic(uint16_t targetX, uint16_t targetY,
                                        CO2_DiffusionSensor_t* sensors, uint8_t sensorCount)
{
    float weightSum = 0.0f;
    float weightedSum = 0.0f;
    float totalDistance = 0.0f;
    float avgDistance = 0.0f;
    float powerParam;
    uint8_t validCount = 0;
    uint8_t i;
    
    if (sensors == NULL || sensorCount == 0)
    {
        return 400;
    }
    
    for (i = 0; i < sensorCount; i++)
    {
        if (sensors[i].enabled)
        {
            float distance = IDW_CalculateDistance(
                targetX, targetY,
                sensors[i].xPos, sensors[i].yPos
            );
            
            totalDistance += distance;
            validCount++;
        }
    }
    
    if (validCount == 0)
    {
        return 400;
    }
    
    avgDistance = totalDistance / (float)validCount;
    powerParam = IDW_CalculateDynamicPowerParam(validCount, avgDistance);
    
    for (i = 0; i < sensorCount; i++)
    {
        if (sensors[i].enabled)
        {
            float distance = IDW_CalculateDistance(
                targetX, targetY,
                sensors[i].xPos, sensors[i].yPos
            );
            
            if (distance < 1.0f)
            {
                return sensors[i].currentCO2;
            }
            
            float weight = IDW_CalculateWeight(distance, powerParam);
            
            weightSum += weight;
            weightedSum += weight * (float)sensors[i].currentCO2;
        }
    }
    
    if (weightSum > 0.0f)
    {
        return (uint16_t)(weightedSum / weightSum + 0.5f);
    }
    
    return 400;
}

void CO2_Heatmap_InterpolateIDW(CO2_Heatmap_t* heatmap, CO2_DiffusionSensor_t* sensors, uint8_t count)
{
    uint8_t i;
    uint16_t minVal = 0xFFFF;
    uint16_t maxVal = 0;
    uint32_t totalVal = 0;
    uint16_t gridX, gridY;
    
    if (heatmap == NULL || sensors == NULL)
    {
        return;
    }
    
    for (i = 0; i < CO2_SENSOR_MAX_LOCATIONS; i++)
    {
        gridX = (uint16_t)((heatmap->cells[i].col + 1) * 250);
        gridY = (uint16_t)((heatmap->cells[i].row + 1) * 250);
        
        uint8_t j;
        uint8_t hasSensor = 0;
        
        for (j = 0; j < count; j++)
        {
            if (sensors[j].enabled && sensors[j].location == heatmap->cells[i].location)
            {
                heatmap->cells[i].co2Value = sensors[j].currentCO2;
                hasSensor = 1;
                break;
            }
        }
        
        if (!hasSensor)
        {
            heatmap->cells[i].co2Value = IDW_InterpolatePoint(gridX, gridY, sensors, count);
        }
        
        if (heatmap->cells[i].co2Value < minVal)
        {
            minVal = heatmap->cells[i].co2Value;
        }
        if (heatmap->cells[i].co2Value > maxVal)
        {
            maxVal = heatmap->cells[i].co2Value;
        }
        totalVal += heatmap->cells[i].co2Value;
    }
    
    heatmap->minValue = minVal;
    heatmap->maxValue = maxVal;
    heatmap->avgValue = (uint16_t)(totalVal / CO2_SENSOR_MAX_LOCATIONS);
    heatmap->updateTime = uwTick;
}

void CO2_Heatmap_InterpolateIDW_Dynamic(CO2_Heatmap_t* heatmap, CO2_DiffusionSensor_t* sensors, uint8_t count)
{
    uint8_t i;
    uint16_t minVal = 0xFFFF;
    uint16_t maxVal = 0;
    uint32_t totalVal = 0;
    uint16_t gridX, gridY;
    
    if (heatmap == NULL || sensors == NULL)
    {
        return;
    }
    
    for (i = 0; i < CO2_SENSOR_MAX_LOCATIONS; i++)
    {
        gridX = (uint16_t)((heatmap->cells[i].col + 1) * 250);
        gridY = (uint16_t)((heatmap->cells[i].row + 1) * 250);
        
        uint8_t j;
        uint8_t hasSensor = 0;
        
        for (j = 0; j < count; j++)
        {
            if (sensors[j].enabled && sensors[j].location == heatmap->cells[i].location)
            {
                heatmap->cells[i].co2Value = sensors[j].currentCO2;
                hasSensor = 1;
                break;
            }
        }
        
        if (!hasSensor)
        {
            heatmap->cells[i].co2Value = IDW_InterpolatePoint_Dynamic(gridX, gridY, sensors, count);
        }
        
        if (heatmap->cells[i].co2Value < minVal)
        {
            minVal = heatmap->cells[i].co2Value;
        }
        if (heatmap->cells[i].co2Value > maxVal)
        {
            maxVal = heatmap->cells[i].co2Value;
        }
        totalVal += heatmap->cells[i].co2Value;
    }
    
    heatmap->minValue = minVal;
    heatmap->maxValue = maxVal;
    heatmap->avgValue = (uint16_t)(totalVal / CO2_SENSOR_MAX_LOCATIONS);
    heatmap->updateTime = uwTick;
}

uint16_t CO2_Heatmap_GetValueAt(CO2_Heatmap_t* heatmap, uint8_t row, uint8_t col)
{
    uint8_t i;
    
    if (heatmap == NULL || row >= 3 || col >= 3)
    {
        return 0;
    }
    
    for (i = 0; i < CO2_SENSOR_MAX_LOCATIONS; i++)
    {
        if (heatmap->cells[i].row == row && heatmap->cells[i].col == col)
        {
            return heatmap->cells[i].co2Value;
        }
    }
    
    return 0;
}

uint8_t CO2_Heatmap_GetColorIndex(uint16_t value, uint16_t minVal, uint16_t maxVal)
{
    uint16_t range;
    float ratio;
    
    if (maxVal <= minVal)
    {
        return 4;
    }
    
    range = maxVal - minVal;
    if (range == 0)
    {
        return 4;
    }
    
    ratio = (float)(value - minVal) / range;
    
    if (ratio < 0.2f)
    {
        return 0;
    }
    else if (ratio < 0.4f)
    {
        return 1;
    }
    else if (ratio < 0.6f)
    {
        return 2;
    }
    else if (ratio < 0.8f)
    {
        return 3;
    }
    else
    {
        return 4;
    }
}

void CO2_Distribution_AddHistory(uint8_t sensorId, uint16_t co2Value)
{
    if (sensorId >= CO2_SENSOR_COUNT)
    {
        return;
    }
    
    g_CO2_Distribution_Handle.sensors[sensorId].history[g_CO2_Distribution_Handle.sensors[sensorId].historyIndex].co2Value = co2Value;
    g_CO2_Distribution_Handle.sensors[sensorId].history[g_CO2_Distribution_Handle.sensors[sensorId].historyIndex].timestamp = uwTick;
    g_CO2_Distribution_Handle.sensors[sensorId].history[g_CO2_Distribution_Handle.sensors[sensorId].historyIndex].valid = 1;
    
    g_CO2_Distribution_Handle.sensors[sensorId].historyIndex = 
        (g_CO2_Distribution_Handle.sensors[sensorId].historyIndex + 1) % CO2_HISTORY_SIZE;
    
    if (co2Value < g_CO2_Distribution_Handle.sensors[sensorId].minCO2)
    {
        g_CO2_Distribution_Handle.sensors[sensorId].minCO2 = co2Value;
    }
    if (co2Value > g_CO2_Distribution_Handle.sensors[sensorId].maxCO2)
    {
        g_CO2_Distribution_Handle.sensors[sensorId].maxCO2 = co2Value;
    }
    
    g_CO2_Distribution_Handle.sensors[sensorId].lastCO2 = g_CO2_Distribution_Handle.sensors[sensorId].currentCO2;
    g_CO2_Distribution_Handle.sensors[sensorId].currentCO2 = co2Value;
}

float CO2_Distribution_GetRateOfChange(uint8_t sensorId)
{
    CO2_SensorHistory_t* history;
    uint8_t oldestIdx;
    uint32_t timeDiff;
    int16_t co2Diff;
    
    if (sensorId >= CO2_SENSOR_COUNT)
    {
        return 0.0f;
    }
    
    history = g_CO2_Distribution_Handle.sensors[sensorId].history;
    oldestIdx = g_CO2_Distribution_Handle.sensors[sensorId].historyIndex;
    
    if (history[oldestIdx].timestamp == 0)
    {
        return 0.0f;
    }
    
    timeDiff = uwTick - history[oldestIdx].timestamp;
    co2Diff = (int16_t)g_CO2_Distribution_Handle.sensors[sensorId].currentCO2 - 
               (int16_t)history[oldestIdx].co2Value;
    
    if (timeDiff > 0)
    {
        return (float)co2Diff / (float)timeDiff * 1000.0f;
    }
    
    return 0.0f;
}

void CO2_Distribution_AnalyzeDistribution(void)
{
    g_CO2_Distribution_Handle.distributionVariance = CO2_Distribution_CalculateVariance();
    
    g_CO2_Distribution_Handle.distributionUniform = 
        (g_CO2_Distribution_Handle.distributionVariance < CO2_DISTRIBUTION_THRESHOLD) ? 1 : 0;
}

float CO2_Distribution_CalculateVariance(void)
{
    uint8_t i;
    uint16_t values[CO2_SENSOR_COUNT];
    uint8_t count = 0;
    float mean = 0.0f;
    float variance = 0.0f;
    float diff;
    
    for (i = 0; i < CO2_SENSOR_COUNT; i++)
    {
        if (g_CO2_Distribution_Handle.sensors[i].enabled)
        {
            values[count] = g_CO2_Distribution_Handle.sensors[i].currentCO2;
            mean += values[count];
            count++;
        }
    }
    
    if (count == 0)
    {
        return 0.0f;
    }
    
    mean = mean / count;
    
    for (i = 0; i < count; i++)
    {
        diff = (float)values[i] - mean;
        variance += diff * diff;
    }
    
    variance = variance / count;
    
    return variance;
}

uint16_t CO2_Distribution_GetMaxDiff(void)
{
    uint8_t i;
    uint16_t minVal = 0xFFFF;
    uint16_t maxVal = 0;
    
    for (i = 0; i < CO2_SENSOR_COUNT; i++)
    {
        if (g_CO2_Distribution_Handle.sensors[i].enabled)
        {
            if (g_CO2_Distribution_Handle.sensors[i].currentCO2 < minVal)
            {
                minVal = g_CO2_Distribution_Handle.sensors[i].currentCO2;
            }
            if (g_CO2_Distribution_Handle.sensors[i].currentCO2 > maxVal)
            {
                maxVal = g_CO2_Distribution_Handle.sensors[i].currentCO2;
            }
        }
    }
    
    if (maxVal > minVal)
    {
        return maxVal - minVal;
    }
    
    return 0;
}

uint16_t CO2_Distribution_GetMin(void)
{
    uint8_t i;
    uint16_t minVal = 0xFFFF;
    
    for (i = 0; i < CO2_SENSOR_COUNT; i++)
    {
        if (g_CO2_Distribution_Handle.sensors[i].enabled)
        {
            if (g_CO2_Distribution_Handle.sensors[i].currentCO2 < minVal)
            {
                minVal = g_CO2_Distribution_Handle.sensors[i].currentCO2;
            }
        }
    }
    
    return (minVal == 0xFFFF) ? 0 : minVal;
}

uint16_t CO2_Distribution_GetMax(void)
{
    uint8_t i;
    uint16_t maxVal = 0;
    
    for (i = 0; i < CO2_SENSOR_COUNT; i++)
    {
        if (g_CO2_Distribution_Handle.sensors[i].enabled)
        {
            if (g_CO2_Distribution_Handle.sensors[i].currentCO2 > maxVal)
            {
                maxVal = g_CO2_Distribution_Handle.sensors[i].currentCO2;
            }
        }
    }
    
    return maxVal;
}

uint16_t CO2_Distribution_GetAverage(void)
{
    uint8_t i;
    uint32_t sum = 0;
    uint8_t count = 0;
    
    for (i = 0; i < CO2_SENSOR_COUNT; i++)
    {
        if (g_CO2_Distribution_Handle.sensors[i].enabled)
        {
            sum += g_CO2_Distribution_Handle.sensors[i].currentCO2;
            count++;
        }
    }
    
    if (count == 0)
    {
        return 0;
    }
    
    return (uint16_t)(sum / count);
}

extern uint8_t g_currentVentilationSpeed;

uint8_t Leakage_DetectByGradient(void)
{
    uint8_t i;
    uint8_t leakDetected = 0;
    float dynamicThreshold;
    float greenhouseVolume;
    
    if (g_SystemConfig.greenhouseVolumeCubicM > 0.0f)
    {
        greenhouseVolume = g_SystemConfig.greenhouseVolumeCubicM;
    }
    else
    {
        greenhouseVolume = GREENHOUSE_VOLUME_CUBIC_M;
    }
    
    dynamicThreshold = Leakage_CalculateDynamicThreshold(
        g_currentVentilationSpeed, 
        greenhouseVolume
    );
    
    for (i = 0; i < CO2_SENSOR_COUNT; i++)
    {
        if (g_CO2_Distribution_Handle.sensors[i].enabled)
        {
            float rate = CO2_Distribution_GetRateOfChange(i);
            
            if (rate > dynamicThreshold)
            {
                uint16_t co2Diff = (uint16_t)((int16_t)g_CO2_Distribution_Handle.sensors[i].currentCO2 - 
                                               (int16_t)g_CO2_Distribution_Handle.referenceCO2);
                
                if (co2Diff > CO2_LEAKAGE_THRESHOLD_PPM)
                {
                    if (g_CO2_Distribution_Handle.leakCount < 5)
                    {
                        g_CO2_Distribution_Handle.detectedLeaks[g_CO2_Distribution_Handle.leakCount].level = 
                            Leakage_EvaluateLevel(co2Diff, (int16_t)rate);
                        g_CO2_Distribution_Handle.detectedLeaks[g_CO2_Distribution_Handle.leakCount].location = 
                            g_CO2_Distribution_Handle.sensors[i].location;
                        g_CO2_Distribution_Handle.detectedLeaks[g_CO2_Distribution_Handle.leakCount].detectedCO2 = 
                            g_CO2_Distribution_Handle.sensors[i].currentCO2;
                        g_CO2_Distribution_Handle.detectedLeaks[g_CO2_Distribution_Handle.leakCount].gradient = (int16_t)rate;
                        g_CO2_Distribution_Handle.detectedLeaks[g_CO2_Distribution_Handle.leakCount].detectedTime = uwTick;
                        g_CO2_Distribution_Handle.detectedLeaks[g_CO2_Distribution_Handle.leakCount].confirmed = 0;
                        g_CO2_Distribution_Handle.detectedLeaks[g_CO2_Distribution_Handle.leakCount].falseAlarmCount = 0;
                        
                        g_CO2_Distribution_Handle.leakCount++;
                        leakDetected = 1;
                    }
                }
            }
        }
    }
    
    return leakDetected;
}

uint8_t Leakage_DetectByDistribution(void)
{
    uint16_t maxDiff = CO2_Distribution_GetMaxDiff();
    
    if (maxDiff > CO2_LEAKAGE_THRESHOLD_PPM)
    {
        return 1;
    }
    
    return 0;
}

Leakage_Level_t Leakage_EvaluateLevel(uint16_t co2Diff, int16_t gradient)
{
    if (co2Diff > 500 || gradient > 200)
    {
        return LEAKAGE_CRITICAL;
    }
    else if (co2Diff > 300 || gradient > 100)
    {
        return LEAKAGE_HIGH;
    }
    else if (co2Diff > 200 || gradient > 50)
    {
        return LEAKAGE_MEDIUM;
    }
    else if (co2Diff > CO2_LEAKAGE_THRESHOLD_PPM)
    {
        return LEAKAGE_LOW;
    }
    
    return LEAKAGE_NONE;
}

float Leakage_CalculateDynamicThreshold(uint8_t ventilationSpeed, float greenhouseVolume)
{
    float threshold = LEAKAGE_GRADIENT_BASE_THRESHOLD;
    float volumeFactor;
    float ventilationFactor;
    
    if (greenhouseVolume <= 0.0f)
    {
        greenhouseVolume = GREENHOUSE_VOLUME_CUBIC_M;
    }
    
    volumeFactor = 1.0f / (greenhouseVolume / 100.0f);
    if (volumeFactor < 0.3f) volumeFactor = 0.3f;
    if (volumeFactor > 2.0f) volumeFactor = 2.0f;
    
    if (ventilationSpeed == 0)
    {
        ventilationFactor = 2.0f;
    }
    else if (ventilationSpeed < VENTILATION_LOW_SPEED_THRESHOLD)
    {
        ventilationFactor = 1.5f;
    }
    else
    {
        ventilationFactor = 1.0f;
    }
    
    threshold *= volumeFactor * ventilationFactor;
    
    if (threshold > LEAKAGE_MAX_THRESHOLD)
    {
        threshold = LEAKAGE_MAX_THRESHOLD;
    }
    
    return threshold;
}

uint8_t Leakage_DetectDynamic(float rate, uint8_t ventilationSpeed)
{
    float greenhouseVolume;
    float dynamicThreshold;
    
    if (g_SystemConfig.greenhouseVolumeCubicM > 0.0f)
    {
        greenhouseVolume = g_SystemConfig.greenhouseVolumeCubicM;
    }
    else
    {
        greenhouseVolume = GREENHOUSE_VOLUME_CUBIC_M;
    }
    
    dynamicThreshold = Leakage_CalculateDynamicThreshold(ventilationSpeed, greenhouseVolume);
    
    if (rate > dynamicThreshold)
    {
        return 1;
    }
    
    return 0;
}

static uint8_t g_currentVentilationSpeed = 0;

void Leakage_SetVentilationSpeed(uint8_t speed)
{
    if (speed > 100) speed = 100;
    g_currentVentilationSpeed = speed;
}

uint8_t Leakage_Detect(void)
{
    uint8_t leak1, leak2;
    
    if (!g_CO2_Distribution_Handle.enabled)
    {
        return 0;
    }
    
    leak1 = Leakage_DetectByGradient();
    leak2 = Leakage_DetectByDistribution();
    
    return (leak1 || leak2) ? 1 : 0;
}

void Leakage_Clear(void)
{
    memset(g_CO2_Distribution_Handle.detectedLeaks, 0, sizeof(g_CO2_Distribution_Handle.detectedLeaks));
    g_CO2_Distribution_Handle.leakCount = 0;
}

void Leakage_Confirm(uint8_t leakIndex)
{
    if (leakIndex >= g_CO2_Distribution_Handle.leakCount)
    {
        return;
    }
    
    g_CO2_Distribution_Handle.detectedLeaks[leakIndex].confirmed = 1;
}

void Leakage_FalseAlarm(uint8_t leakIndex)
{
    if (leakIndex >= g_CO2_Distribution_Handle.leakCount)
    {
        return;
    }
    
    g_CO2_Distribution_Handle.detectedLeaks[leakIndex].falseAlarmCount++;
}

uint8_t CO2_Distribution_FindDeadZone(Sensor_Location_t* location)
{
    uint8_t i;
    uint16_t avgCO2;
    int16_t maxDiff = 0;
    uint8_t deadZoneIndex = 0;
    uint8_t found = 0;
    
    if (location == NULL)
    {
        return 0;
    }
    
    avgCO2 = CO2_Distribution_GetAverage();
    
    for (i = 0; i < CO2_SENSOR_COUNT; i++)
    {
        if (g_CO2_Distribution_Handle.sensors[i].enabled)
        {
            int16_t diff = (int16_t)avgCO2 - (int16_t)g_CO2_Distribution_Handle.sensors[i].currentCO2;
            
            if (diff > maxDiff && diff > CO2_DISTRIBUTION_THRESHOLD)
            {
                maxDiff = diff;
                deadZoneIndex = i;
                found = 1;
            }
        }
    }
    
    if (found)
    {
        *location = g_CO2_Distribution_Handle.sensors[deadZoneIndex].location;
    }
    
    return found;
}

uint8_t CO2_Distribution_NeedFanAdjustment(int16_t* targetAngle)
{
    Sensor_Location_t deadZone;
    uint16_t variance;
    
    if (targetAngle == NULL)
    {
        return 0;
    }
    
    variance = (uint16_t)CO2_Distribution_CalculateVariance();
    
    if (variance > CO2_DISTRIBUTION_THRESHOLD)
    {
        if (CO2_Distribution_FindDeadZone(&deadZone))
        {
            switch (deadZone)
            {
                case LOCATION_NW:
                case LOCATION_N:
                case LOCATION_NE:
                    *targetAngle = 45;
                    break;
                case LOCATION_SW:
                case LOCATION_S:
                case LOCATION_SE:
                    *targetAngle = 135;
                    break;
                case LOCATION_W:
                    *targetAngle = 0;
                    break;
                case LOCATION_E:
                    *targetAngle = 180;
                    break;
                default:
                    *targetAngle = 90;
                    break;
            }
            return 1;
        }
    }
    
    return 0;
}

void CO2_Distribution_SuggestFanAdjustment(void)
{
    int16_t targetAngle;
    
    if (g_CO2_Distribution_Handle.autoAdjustFan)
    {
        if (CO2_Distribution_NeedFanAdjustment(&targetAngle))
        {
        }
    }
}

void CO2_Distribution_Process(void)
{
    if (!g_CO2_Distribution_Handle.enabled)
    {
        return;
    }
    
    CO2_Distribution_GenerateDistribution();
    CO2_Distribution_AnalyzeDistribution();
    
    CO2_Heatmap_Update(&g_CO2_Distribution_Handle.heatmap, 
                        g_CO2_Distribution_Handle.sensors, 
                        CO2_SENSOR_COUNT);
    
    if (uwTick - g_CO2_Distribution_Handle.lastLeakCheckTime > 5000)
    {
        Leakage_Detect();
        g_CO2_Distribution_Handle.lastLeakCheckTime = uwTick;
    }
    
    if (g_CO2_Distribution_Handle.autoAdjustFan)
    {
        CO2_Distribution_SuggestFanAdjustment();
    }
}

uint8_t CO2_Distribution_IsEnabled(void)
{
    return g_CO2_Distribution_Handle.enabled;
}

uint8_t CO2_Distribution_ValidSensorCount(void)
{
    uint8_t i;
    uint8_t count = 0;
    
    for (i = 0; i < CO2_SENSOR_COUNT; i++)
    {
        if (g_CO2_Distribution_Handle.sensors[i].enabled)
        {
            count++;
        }
    }
    
    return count;
}

uint32_t CO2_Distribution_GetLastUpdateTime(void)
{
    return g_CO2_Distribution_Handle.lastUpdateTime;
}
