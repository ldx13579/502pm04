#ifndef __WEATHER_API_H
#define __WEATHER_API_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f10x.h"

#define WEATHER_API_MAX_HOURS          24
#define WEATHER_API_MAX_DAYS           7
#define WEATHER_API_KEY_MAX_LEN        64
#define WEATHER_API_CITY_MAX_LEN       32
#define WEATHER_API_URL_MAX_LEN        128
#define WEATHER_API_RESPONSE_MAX_LEN   2048

#define WEATHER_PEAK_HOUR_START        8
#define WEATHER_PEAK_HOUR_END          22

typedef enum {
    WEATHER_OK = 0,
    WEATHER_ERROR,
    WEATHER_TIMEOUT,
    WEATHER_NO_DATA,
    WEATHER_PARSE_ERROR,
    WEATHER_NOT_CONNECTED
} Weather_Status_t;

typedef enum {
    WEATHER_SUNNY = 0,
    WEATHER_CLOUDY,
    WEATHER_OVERCAST,
    WEATHER_RAIN,
    WEATHER_HEAVY_RAIN,
    WEATHER_SNOW,
    WEATHER_FOG,
    WEATHER_UNKNOWN
} Weather_Type_t;

typedef struct {
    uint8_t hour;
    float temperature;
    float humidity;
    int16_t cloudRate;
    float estimatedLux;
    Weather_Type_t weatherType;
} Weather_Hourly_t;

typedef struct {
    uint8_t day;
    uint8_t month;
    uint16_t year;
    float tempMax;
    float tempMin;
    float avgHumidity;
    Weather_Type_t weatherType;
    Weather_Hourly_t hourlyData[WEATHER_API_MAX_HOURS];
    uint8_t hourlyCount;
} Weather_Daily_t;

typedef struct {
    float minLux;
    float maxLux;
    float avgLux;
    uint8_t peakHourStart;
    uint8_t peakHourEnd;
    uint8_t hasHighLightPeriod;
} Weather_LightAnalysis_t;

typedef struct {
    char apiKey[WEATHER_API_KEY_MAX_LEN + 1];
    char city[WEATHER_API_CITY_MAX_LEN + 1];
    char cityId[16];
    float latitude;
    float longitude;
} Weather_Config_t;

typedef struct {
    Weather_Config_t config;
    Weather_Daily_t forecast[WEATHER_API_MAX_DAYS];
    uint8_t forecastCount;
    Weather_LightAnalysis_t lightAnalysis;
    uint32_t lastUpdateTime;
    uint8_t dataValid;
    uint8_t enabled;
} Weather_Handle_t;

extern Weather_Handle_t g_Weather_Handle;

void Weather_Init(void);
void Weather_Configure(const char* apiKey, const char* city, const char* cityId);
void Weather_ConfigureLocation(float latitude, float longitude);

Weather_Status_t Weather_FetchForecast(void);
Weather_Status_t Weather_FetchHourly(uint8_t dayOffset);

Weather_Status_t Weather_GetTomorrowForecast(Weather_Daily_t* forecast);
Weather_Status_t Weather_GetHourlyData(uint8_t dayOffset, uint8_t hour, Weather_Hourly_t* hourly);

Weather_Status_t Weather_AnalyzeLightCurve(uint8_t dayOffset, Weather_LightAnalysis_t* analysis);
float Weather_CalculateLuxFromCloudRate(int16_t cloudRate, uint8_t hour);
float Weather_CalculateLuxFromWeather(Weather_Type_t weatherType, uint8_t hour);

uint8_t Weather_IsPeakHour(uint8_t hour);
uint8_t Weather_FindBestPrechargeWindow(uint8_t* startHour, uint8_t* endHour);
uint8_t Weather_FindLowLightPeriod(uint8_t* startHour, uint8_t* endHour);

Weather_Status_t Weather_ParseJSON(const char* jsonData, Weather_Daily_t* forecast, uint8_t maxDays);
Weather_Status_t Weather_ParseQWeather(const char* jsonData, Weather_Daily_t* forecast);
Weather_Status_t Weather_ParseHeWeather(const char* jsonData, Weather_Daily_t* forecast);

void Weather_GenerateMockData(Weather_Daily_t* forecast);
void Weather_GenerateTypicalDay(Weather_Hourly_t* hourlyData, uint8_t count);

void Weather_Enable(void);
void Weather_Disable(void);
uint8_t Weather_IsDataValid(void);
uint32_t Weather_GetLastUpdateTime(void);

Weather_Type_t Weather_GetTypeFromString(const char* str);
const char* Weather_GetStringFromType(Weather_Type_t type);

#ifdef __cplusplus
}
#endif

#endif
