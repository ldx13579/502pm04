#ifndef __EEPROM_H
#define __EEPROM_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f10x.h"
#include "config.h"

#define EEPROM_ADDR_WRITE       0xA0
#define EEPROM_ADDR_READ        0xA1
#define EEPROM_PAGE_SIZE        8
#define EEPROM_SIZE             256

#define EEPROM_MAGIC_NUMBER     0x5A5A

#define EEPROM_ADDR_MAGIC       0x00
#define EEPROM_ADDR_CONFIG      0x04
#define EEPROM_ADDR_RTC_SAVE    0x20
#define EEPROM_ADDR_DAILY_LOG   0x40
#define EEPROM_ADDR_TOTAL       0x60
#define EEPROM_ADDR_HOUR_LOG    0x80

#define MAX_HOUR_LOGS           24
#define MAX_DAILY_LOGS          7

typedef struct {
    uint16_t magic;
    uint8_t version;
    uint8_t reserved;
} EEPROM_Header_t;

typedef struct {
    uint8_t cropType;
    uint8_t lai_int;
    uint8_t lai_frac;
    uint16_t tempThresholdHigh;
    uint16_t tempThresholdLow;
    uint8_t humidityThresholdHigh;
    uint8_t reserved[3];
} EEPROM_Config_t;

typedef struct {
    uint32_t timestamp;
    uint32_t releaseAmount;
    float efficiency;
} HourlyLog_t;

typedef struct {
    uint8_t day;
    uint8_t month;
    uint16_t year;
    uint32_t totalRelease;
    float avgEfficiency;
} DailyLog_t;

void EEPROM_Init(void);
uint8_t EEPROM_WriteByte(uint8_t addr, uint8_t data);
uint8_t EEPROM_ReadByte(uint8_t addr, uint8_t* data);
uint8_t EEPROM_WritePage(uint8_t addr, uint8_t* data, uint8_t len);
uint8_t EEPROM_ReadBuffer(uint8_t addr, uint8_t* data, uint8_t len);
uint8_t EEPROM_WriteWord(uint8_t addr, uint16_t data);
uint8_t EEPROM_ReadWord(uint8_t addr, uint16_t* data);
uint8_t EEPROM_WriteDword(uint8_t addr, uint32_t data);
uint8_t EEPROM_ReadDword(uint8_t addr, uint32_t* data);
uint8_t EEPROM_WriteFloat(uint8_t addr, float data);
uint8_t EEPROM_ReadFloat(uint8_t addr, float* data);

uint8_t EEPROM_SaveConfig(void);
uint8_t EEPROM_LoadConfig(void);
uint8_t EEPROM_SaveHourlyLog(uint8_t hour, uint32_t amount, float efficiency);
uint8_t EEPROM_LoadHourlyLog(uint8_t hour, HourlyLog_t* log);
uint8_t EEPROM_SaveDailyLog(uint8_t index, DailyLog_t* log);
uint8_t EEPROM_LoadDailyLog(uint8_t index, DailyLog_t* log);
uint8_t EEPROM_SaveTotalAmount(uint32_t total);
uint8_t EEPROM_LoadTotalAmount(uint32_t* total);

uint8_t EEPROM_SaveRTCTime(DateTime_t* datetime);
uint8_t EEPROM_LoadRTCTime(DateTime_t* datetime);

uint8_t EEPROM_Format(void);
uint8_t EEPROM_CheckValid(void);

#ifdef __cplusplus
}
#endif

#endif
