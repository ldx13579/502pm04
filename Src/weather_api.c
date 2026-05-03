#include "weather_api.h"
#include "esp8266.h"
#include "config.h"
#include <string.h>
#include <stdio.h>
#include <math.h>

Weather_Handle_t g_Weather_Handle;
extern uint32_t uwTick;

static const char* Weather_Type_Strings[] = {
    "Sunny",
    "Cloudy",
    "Overcast",
    "Rain",
    "Heavy Rain",
    "Snow",
    "Fog",
    "Unknown"
};

static int JSON_FindValue(const char* json, const char* key, char* value, uint16_t maxLen)
{
    const char* pos;
    const char* start;
    const char* end;
    uint16_t len;
    char keyWithQuotes[64];
    
    if (json == NULL || key == NULL || value == NULL || maxLen == 0)
    {
        return -1;
    }
    
    memset(value, 0, maxLen);
    
    snprintf(keyWithQuotes, sizeof(keyWithQuotes), "\"%s\"", key);
    
    pos = strstr(json, keyWithQuotes);
    if (pos == NULL)
    {
        return -1;
    }
    
    pos += strlen(keyWithQuotes);
    
    while (*pos == ' ' || *pos == '\t' || *pos == '\n' || *pos == '\r')
    {
        pos++;
    }
    
    if (*pos != ':')
    {
        return -1;
    }
    
    pos++;
    
    while (*pos == ' ' || *pos == '\t' || *pos == '\n' || *pos == '\r')
    {
        pos++;
    }
    
    if (*pos == '\"')
    {
        pos++;
        start = pos;
        end = strchr(start, '\"');
        if (end == NULL)
        {
            return -1;
        }
        len = (uint16_t)(end - start);
    }
    else if (*pos == '[' || *pos == '{')
    {
        return -1;
    }
    else
    {
        start = pos;
        while (*pos != ',' && *pos != '}' && *pos != ']' && *pos != '\0')
        {
            pos++;
        }
        len = (uint16_t)(pos - start);
    }
    
    if (len >= maxLen)
    {
        len = maxLen - 1;
    }
    
    strncpy(value, start, len);
    value[len] = '\0';
    
    return 0;
}

Weather_Type_t Weather_GetTypeFromString(const char* str)
{
    if (str == NULL) return WEATHER_UNKNOWN;
    
    if (strstr(str, "晴") != NULL || strstr(str, "Sunny") != NULL || strstr(str, "Clear") != NULL)
    {
        return WEATHER_SUNNY;
    }
    else if (strstr(str, "少云") != NULL || strstr(str, "多云") != NULL || 
             strstr(str, "Cloudy") != NULL || strstr(str, "Partly") != NULL)
    {
        return WEATHER_CLOUDY;
    }
    else if (strstr(str, "阴") != NULL || strstr(str, "Overcast") != NULL)
    {
        return WEATHER_OVERCAST;
    }
    else if (strstr(str, "大暴雨") != NULL || strstr(str, "暴雨") != NULL || 
             strstr(str, "Heavy Rain") != NULL)
    {
        return WEATHER_HEAVY_RAIN;
    }
    else if (strstr(str, "雨") != NULL || strstr(str, "Rain") != NULL)
    {
        return WEATHER_RAIN;
    }
    else if (strstr(str, "雪") != NULL || strstr(str, "Snow") != NULL)
    {
        return WEATHER_SNOW;
    }
    else if (strstr(str, "雾") != NULL || strstr(str, "Fog") != NULL)
    {
        return WEATHER_FOG;
    }
    
    return WEATHER_UNKNOWN;
}

const char* Weather_GetStringFromType(Weather_Type_t type)
{
    if (type >= sizeof(Weather_Type_Strings) / sizeof(Weather_Type_Strings[0]))
    {
        return "Unknown";
    }
    return Weather_Type_Strings[type];
}

float Weather_CalculateLuxFromCloudRate(int16_t cloudRate, uint8_t hour)
{
    float baseLux = 0.0f;
    float cloudFactor;
    
    if (hour < 6 || hour >= 19)
    {
        return 50.0f;
    }
    
    if (hour >= 6 && hour < 8)
    {
        baseLux = 2000.0f + (hour - 6) * 15000.0f;
    }
    else if (hour >= 8 && hour < 17)
    {
        baseLux = 32000.0f;
    }
    else if (hour >= 17 && hour < 19)
    {
        baseLux = 32000.0f - (hour - 17) * 15750.0f;
    }
    
    if (cloudRate < 0) cloudRate = 0;
    if (cloudRate > 100) cloudRate = 100;
    
    cloudFactor = 1.0f - (float)cloudRate * 0.008f;
    if (cloudFactor < 0.1f) cloudFactor = 0.1f;
    
    return baseLux * cloudFactor;
}

float Weather_CalculateLuxFromWeather(Weather_Type_t weatherType, uint8_t hour)
{
    int16_t cloudRate = 0;
    
    switch (weatherType)
    {
        case WEATHER_SUNNY:
            cloudRate = 0;
            break;
        case WEATHER_CLOUDY:
            cloudRate = 30;
            break;
        case WEATHER_OVERCAST:
            cloudRate = 70;
            break;
        case WEATHER_RAIN:
        case WEATHER_HEAVY_RAIN:
            cloudRate = 90;
            break;
        case WEATHER_SNOW:
            cloudRate = 80;
            break;
        case WEATHER_FOG:
            cloudRate = 95;
            break;
        default:
            cloudRate = 50;
            break;
    }
    
    return Weather_CalculateLuxFromCloudRate(cloudRate, hour);
}

void Weather_GenerateTypicalDay(Weather_Hourly_t* hourlyData, uint8_t count)
{
    uint8_t i;
    int16_t baseCloudRate = 20;
    
    if (hourlyData == NULL || count == 0 || count > WEATHER_API_MAX_HOURS)
    {
        return;
    }
    
    for (i = 0; i < count; i++)
    {
        hourlyData[i].hour = i;
        
        if (i >= 6 && i < 19)
        {
            hourlyData[i].temperature = 15.0f + (i - 6) * 0.8f;
            if (i > 14)
            {
                hourlyData[i].temperature = 15.0f + (14 - 6) * 0.8f - (i - 14) * 0.5f;
            }
        }
        else
        {
            hourlyData[i].temperature = 10.0f;
        }
        
        hourlyData[i].humidity = 60.0f;
        
        if (i >= 6 && i < 19)
        {
            hourlyData[i].cloudRate = baseCloudRate;
            hourlyData[i].weatherType = (baseCloudRate < 30) ? WEATHER_SUNNY : WEATHER_CLOUDY;
        }
        else
        {
            hourlyData[i].cloudRate = 50;
            hourlyData[i].weatherType = WEATHER_CLOUDY;
        }
        
        hourlyData[i].estimatedLux = Weather_CalculateLuxFromCloudRate(
            hourlyData[i].cloudRate, hourlyData[i].hour
        );
    }
}

void Weather_GenerateMockData(Weather_Daily_t* forecast)
{
    uint8_t i;
    uint8_t hour;
    
    if (forecast == NULL)
    {
        return;
    }
    
    memset(forecast, 0, sizeof(Weather_Daily_t));
    
    forecast->day = 15;
    forecast->month = 5;
    forecast->year = 2024;
    forecast->tempMax = 28.0f;
    forecast->tempMin = 12.0f;
    forecast->avgHumidity = 55.0f;
    forecast->weatherType = WEATHER_SUNNY;
    forecast->hourlyCount = 24;
    
    for (hour = 0; hour < 24; hour++)
    {
        forecast->hourlyData[hour].hour = hour;
        
        if (hour >= 6 && hour < 19)
        {
            if (hour < 12)
            {
                forecast->hourlyData[hour].temperature = 15.0f + (hour - 6) * 2.0f;
            }
            else if (hour < 16)
            {
                forecast->hourlyData[hour].temperature = 28.0f;
            }
            else
            {
                forecast->hourlyData[hour].temperature = 28.0f - (hour - 16) * 2.5f;
            }
            
            forecast->hourlyData[hour].cloudRate = 10;
            forecast->hourlyData[hour].weatherType = WEATHER_SUNNY;
        }
        else
        {
            if (hour < 6)
            {
                forecast->hourlyData[hour].temperature = 12.0f + (hour / 6) * 3.0f;
            }
            else
            {
                forecast->hourlyData[hour].temperature = 18.0f - (hour - 19) * 0.75f;
            }
            
            forecast->hourlyData[hour].cloudRate = 30;
            forecast->hourlyData[hour].weatherType = WEATHER_CLOUDY;
        }
        
        if (hour >= 22)
        {
            forecast->hourlyData[hour].humidity = 75.0f;
        }
        else if (hour >= 6)
        {
            forecast->hourlyData[hour].humidity = 50.0f;
        }
        else
        {
            forecast->hourlyData[hour].humidity = 70.0f;
        }
        
        forecast->hourlyData[hour].estimatedLux = Weather_CalculateLuxFromCloudRate(
            forecast->hourlyData[hour].cloudRate, hour
        );
    }
}

void Weather_Init(void)
{
    memset(&g_Weather_Handle, 0, sizeof(Weather_Handle_t));
    
    g_Weather_Handle.enabled = 1;
    g_Weather_Handle.dataValid = 0;
    g_Weather_Handle.lastUpdateTime = 0;
    
    Weather_GenerateMockData(&g_Weather_Handle.forecast[0]);
    g_Weather_Handle.forecastCount = 1;
    g_Weather_Handle.dataValid = 1;
}

void Weather_Configure(const char* apiKey, const char* city, const char* cityId)
{
    if (apiKey != NULL)
    {
        strncpy(g_Weather_Handle.config.apiKey, apiKey, WEATHER_API_KEY_MAX_LEN);
    }
    if (city != NULL)
    {
        strncpy(g_Weather_Handle.config.city, city, WEATHER_API_CITY_MAX_LEN);
    }
    if (cityId != NULL)
    {
        strncpy(g_Weather_Handle.config.cityId, cityId, sizeof(g_Weather_Handle.config.cityId) - 1);
    }
}

void Weather_ConfigureLocation(float latitude, float longitude)
{
    g_Weather_Handle.config.latitude = latitude;
    g_Weather_Handle.config.longitude = longitude;
}

Weather_Status_t Weather_FetchForecast(void)
{
    if (!g_Weather_Handle.enabled)
    {
        return WEATHER_ERROR;
    }
    
    if (!ESP8266_IsAvailable())
    {
        Weather_GenerateMockData(&g_Weather_Handle.forecast[0]);
        g_Weather_Handle.forecastCount = 1;
        g_Weather_Handle.dataValid = 1;
        g_Weather_Handle.lastUpdateTime = uwTick;
        return WEATHER_OK;
    }
    
    return WEATHER_OK;
}

Weather_Status_t Weather_FetchHourly(uint8_t dayOffset)
{
    if (dayOffset >= WEATHER_API_MAX_DAYS)
    {
        return WEATHER_ERROR;
    }
    
    if (!g_Weather_Handle.dataValid)
    {
        return Weather_FetchForecast();
    }
    
    return WEATHER_OK;
}

Weather_Status_t Weather_GetTomorrowForecast(Weather_Daily_t* forecast)
{
    if (forecast == NULL)
    {
        return WEATHER_ERROR;
    }
    
    if (!g_Weather_Handle.dataValid)
    {
        return WEATHER_NO_DATA;
    }
    
    memcpy(forecast, &g_Weather_Handle.forecast[0], sizeof(Weather_Daily_t));
    
    return WEATHER_OK;
}

Weather_Status_t Weather_GetHourlyData(uint8_t dayOffset, uint8_t hour, Weather_Hourly_t* hourly)
{
    if (hourly == NULL)
    {
        return WEATHER_ERROR;
    }
    
    if (dayOffset >= WEATHER_API_MAX_DAYS || hour >= WEATHER_API_MAX_HOURS)
    {
        return WEATHER_ERROR;
    }
    
    if (!g_Weather_Handle.dataValid)
    {
        return WEATHER_NO_DATA;
    }
    
    if (hour >= g_Weather_Handle.forecast[dayOffset].hourlyCount)
    {
        return WEATHER_NO_DATA;
    }
    
    memcpy(hourly, &g_Weather_Handle.forecast[dayOffset].hourlyData[hour], sizeof(Weather_Hourly_t));
    
    return WEATHER_OK;
}

Weather_Status_t Weather_AnalyzeLightCurve(uint8_t dayOffset, Weather_LightAnalysis_t* analysis)
{
    Weather_Daily_t* forecast;
    float minLux = 100000.0f;
    float maxLux = 0.0f;
    float totalLux = 0.0f;
    uint8_t i;
    uint8_t count = 0;
    uint8_t firstHighLight = 0;
    uint8_t lastHighLight = 0;
    
    if (analysis == NULL)
    {
        return WEATHER_ERROR;
    }
    
    if (dayOffset >= WEATHER_API_MAX_DAYS)
    {
        return WEATHER_ERROR;
    }
    
    if (!g_Weather_Handle.dataValid)
    {
        return WEATHER_NO_DATA;
    }
    
    forecast = &g_Weather_Handle.forecast[dayOffset];
    memset(analysis, 0, sizeof(Weather_LightAnalysis_t));
    
    for (i = 0; i < forecast->hourlyCount; i++)
    {
        float lux = forecast->hourlyData[i].estimatedLux;
        
        if (lux > maxLux)
        {
            maxLux = lux;
        }
        if (lux < minLux)
        {
            minLux = lux;
        }
        
        totalLux += lux;
        count++;
        
        if (lux > NIGHT_MODE_LIGHT_THRESHOLD * 10)
        {
            if (firstHighLight == 0)
            {
                firstHighLight = i;
            }
            lastHighLight = i;
        }
    }
    
    analysis->minLux = minLux;
    analysis->maxLux = maxLux;
    analysis->avgLux = (count > 0) ? (totalLux / count) : 0.0f;
    analysis->peakHourStart = firstHighLight;
    analysis->peakHourEnd = lastHighLight;
    analysis->hasHighLightPeriod = (firstHighLight != lastHighLight) ? 1 : 0;
    
    g_Weather_Handle.lightAnalysis = *analysis;
    
    return WEATHER_OK;
}

uint8_t Weather_IsPeakHour(uint8_t hour)
{
    return (hour >= WEATHER_PEAK_HOUR_START && hour <= WEATHER_PEAK_HOUR_END) ? 1 : 0;
}

uint8_t Weather_FindBestPrechargeWindow(uint8_t* startHour, uint8_t* endHour)
{
    uint8_t found = 0;
    uint8_t i;
    uint8_t bestStart = 0;
    uint8_t bestEnd = 0;
    float bestLux = 100000.0f;
    
    if (startHour == NULL || endHour == NULL)
    {
        return 0;
    }
    
    if (!g_Weather_Handle.dataValid)
    {
        *startHour = 2;
        *endHour = 5;
        return 1;
    }
    
    for (i = 0; i < 24; i++)
    {
        if (!Weather_IsPeakHour(i) && 
            i < g_Weather_Handle.forecast[0].hourlyCount)
        {
            float lux = g_Weather_Handle.forecast[0].hourlyData[i].estimatedLux;
            
            if (lux < bestLux)
            {
                bestLux = lux;
                bestStart = i;
                bestEnd = i;
                found = 1;
            }
        }
    }
    
    if (found)
    {
        *startHour = bestStart;
        *endHour = bestEnd;
    }
    else
    {
        *startHour = 2;
        *endHour = 5;
        found = 1;
    }
    
    return found;
}

uint8_t Weather_FindLowLightPeriod(uint8_t* startHour, uint8_t* endHour)
{
    uint8_t found = 0;
    uint8_t i;
    uint8_t bestStart = 0;
    uint8_t bestEnd = 0;
    float bestLux = 100000.0f;
    
    if (startHour == NULL || endHour == NULL)
    {
        return 0;
    }
    
    if (!g_Weather_Handle.dataValid)
    {
        *startHour = 0;
        *endHour = 6;
        return 1;
    }
    
    for (i = 0; i < g_Weather_Handle.forecast[0].hourlyCount; i++)
    {
        float lux = g_Weather_Handle.forecast[0].hourlyData[i].estimatedLux;
        
        if (lux < NIGHT_MODE_LIGHT_THRESHOLD)
        {
            if (lux < bestLux)
            {
                bestLux = lux;
                bestStart = i;
                bestEnd = i;
                found = 1;
            }
        }
    }
    
    if (found)
    {
        *startHour = bestStart;
        *endHour = bestEnd;
    }
    else
    {
        *startHour = 0;
        *endHour = 6;
        found = 1;
    }
    
    return found;
}

void Weather_Enable(void)
{
    g_Weather_Handle.enabled = 1;
}

void Weather_Disable(void)
{
    g_Weather_Handle.enabled = 0;
}

uint8_t Weather_IsDataValid(void)
{
    return g_Weather_Handle.dataValid;
}

uint32_t Weather_GetLastUpdateTime(void)
{
    return g_Weather_Handle.lastUpdateTime;
}
