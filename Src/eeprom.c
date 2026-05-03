#include "eeprom.h"
#include "soft_i2c.h"
#include "gpio_config.h"

void EEPROM_Init(void)
{
    I2C_Init(&EEPROM_I2C);
}

uint8_t EEPROM_WriteByte(uint8_t addr, uint8_t data)
{
    I2C_Start(&EEPROM_I2C);
    I2C_WriteByte(&EEPROM_I2C, EEPROM_ADDR_WRITE);
    if (I2C_WaitAck(&EEPROM_I2C)) return 1;
    
    I2C_WriteByte(&EEPROM_I2C, addr);
    if (I2C_WaitAck(&EEPROM_I2C)) return 1;
    
    I2C_WriteByte(&EEPROM_I2C, data);
    if (I2C_WaitAck(&EEPROM_I2C)) return 1;
    
    I2C_Stop(&EEPROM_I2C);
    
    Delay_ms(5);
    
    return 0;
}

uint8_t EEPROM_ReadByte(uint8_t addr, uint8_t* data)
{
    if (data == NULL) return 1;
    
    I2C_Start(&EEPROM_I2C);
    I2C_WriteByte(&EEPROM_I2C, EEPROM_ADDR_WRITE);
    if (I2C_WaitAck(&EEPROM_I2C)) return 1;
    
    I2C_WriteByte(&EEPROM_I2C, addr);
    if (I2C_WaitAck(&EEPROM_I2C)) return 1;
    
    I2C_Start(&EEPROM_I2C);
    I2C_WriteByte(&EEPROM_I2C, EEPROM_ADDR_READ);
    if (I2C_WaitAck(&EEPROM_I2C)) return 1;
    
    *data = I2C_ReadByte(&EEPROM_I2C, 0);
    I2C_Stop(&EEPROM_I2C);
    
    return 0;
}

uint8_t EEPROM_WritePage(uint8_t addr, uint8_t* data, uint8_t len)
{
    uint8_t i;
    
    if (data == NULL || len > EEPROM_PAGE_SIZE) return 1;
    
    I2C_Start(&EEPROM_I2C);
    I2C_WriteByte(&EEPROM_I2C, EEPROM_ADDR_WRITE);
    if (I2C_WaitAck(&EEPROM_I2C)) return 1;
    
    I2C_WriteByte(&EEPROM_I2C, addr);
    if (I2C_WaitAck(&EEPROM_I2C)) return 1;
    
    for (i = 0; i < len; i++)
    {
        I2C_WriteByte(&EEPROM_I2C, data[i]);
        if (I2C_WaitAck(&EEPROM_I2C)) return 1;
    }
    
    I2C_Stop(&EEPROM_I2C);
    
    Delay_ms(5);
    
    return 0;
}

uint8_t EEPROM_ReadBuffer(uint8_t addr, uint8_t* data, uint8_t len)
{
    uint8_t i;
    
    if (data == NULL) return 1;
    
    I2C_Start(&EEPROM_I2C);
    I2C_WriteByte(&EEPROM_I2C, EEPROM_ADDR_WRITE);
    if (I2C_WaitAck(&EEPROM_I2C)) return 1;
    
    I2C_WriteByte(&EEPROM_I2C, addr);
    if (I2C_WaitAck(&EEPROM_I2C)) return 1;
    
    I2C_Start(&EEPROM_I2C);
    I2C_WriteByte(&EEPROM_I2C, EEPROM_ADDR_READ);
    if (I2C_WaitAck(&EEPROM_I2C)) return 1;
    
    for (i = 0; i < len; i++)
    {
        if (i == len - 1)
            data[i] = I2C_ReadByte(&EEPROM_I2C, 0);
        else
            data[i] = I2C_ReadByte(&EEPROM_I2C, 1);
    }
    
    I2C_Stop(&EEPROM_I2C);
    
    return 0;
}

uint8_t EEPROM_WriteWord(uint8_t addr, uint16_t data)
{
    uint8_t buf[2];
    
    buf[0] = (data >> 8) & 0xFF;
    buf[1] = data & 0xFF;
    
    return I2C_WriteMulti(&EEPROM_I2C, EEPROM_ADDR_WRITE, addr, buf, 2);
}

uint8_t EEPROM_ReadWord(uint8_t addr, uint16_t* data)
{
    uint8_t buf[2];
    uint8_t ret;
    
    if (data == NULL) return 1;
    
    ret = I2C_Read(&EEPROM_I2C, EEPROM_ADDR_WRITE, addr, buf, 2);
    if (ret == 0)
    {
        *data = (uint16_t)buf[0] << 8 | buf[1];
    }
    
    return ret;
}

uint8_t EEPROM_WriteDword(uint8_t addr, uint32_t data)
{
    uint8_t buf[4];
    
    buf[0] = (data >> 24) & 0xFF;
    buf[1] = (data >> 16) & 0xFF;
    buf[2] = (data >> 8) & 0xFF;
    buf[3] = data & 0xFF;
    
    return I2C_WriteMulti(&EEPROM_I2C, EEPROM_ADDR_WRITE, addr, buf, 4);
}

uint8_t EEPROM_ReadDword(uint8_t addr, uint32_t* data)
{
    uint8_t buf[4];
    uint8_t ret;
    
    if (data == NULL) return 1;
    
    ret = I2C_Read(&EEPROM_I2C, EEPROM_ADDR_WRITE, addr, buf, 4);
    if (ret == 0)
    {
        *data = (uint32_t)buf[0] << 24 | (uint32_t)buf[1] << 16 | 
                 (uint32_t)buf[2] << 8 | buf[3];
    }
    
    return ret;
}

uint8_t EEPROM_WriteFloat(uint8_t addr, float data)
{
    union {
        float f;
        uint32_t u;
    } convert;
    
    convert.f = data;
    return EEPROM_WriteDword(addr, convert.u);
}

uint8_t EEPROM_ReadFloat(uint8_t addr, float* data)
{
    union {
        float f;
        uint32_t u;
    } convert;
    uint8_t ret;
    
    if (data == NULL) return 1;
    
    ret = EEPROM_ReadDword(addr, &convert.u);
    if (ret == 0)
    {
        *data = convert.f;
    }
    
    return ret;
}

uint8_t EEPROM_CheckValid(void)
{
    uint16_t magic;
    uint8_t ret;
    
    ret = EEPROM_ReadWord(EEPROM_ADDR_MAGIC, &magic);
    if (ret != 0) return 0;
    
    return (magic == EEPROM_MAGIC_NUMBER) ? 1 : 0;
}

uint8_t EEPROM_Format(void)
{
    EEPROM_Header_t header;
    uint8_t ret;
    
    header.magic = EEPROM_MAGIC_NUMBER;
    header.version = 1;
    header.reserved = 0;
    
    ret = EEPROM_WriteWord(EEPROM_ADDR_MAGIC, header.magic);
    if (ret != 0) return ret;
    
    Delay_ms(5);
    
    ret = EEPROM_WriteByte(EEPROM_ADDR_MAGIC + 2, header.version);
    if (ret != 0) return ret;
    
    return 0;
}

uint8_t EEPROM_SaveConfig(void)
{
    EEPROM_Config_t config;
    uint8_t ret;
    uint8_t lai_int, lai_frac;
    
    lai_int = (uint8_t)g_SystemConfig.lai;
    lai_frac = (uint8_t)((g_SystemConfig.lai - lai_int) * 100);
    
    config.cropType = (uint8_t)g_SystemConfig.cropType;
    config.lai_int = lai_int;
    config.lai_frac = lai_frac;
    config.tempThresholdHigh = g_SystemConfig.tempThresholdHigh;
    config.tempThresholdLow = g_SystemConfig.tempThresholdLow;
    config.humidityThresholdHigh = g_SystemConfig.humidityThresholdHigh;
    config.reserved[0] = 0;
    config.reserved[1] = 0;
    config.reserved[2] = 0;
    
    ret = EEPROM_WriteByte(EEPROM_ADDR_CONFIG, config.cropType);
    if (ret != 0) return ret;
    
    ret = EEPROM_WriteByte(EEPROM_ADDR_CONFIG + 1, config.lai_int);
    if (ret != 0) return ret;
    
    ret = EEPROM_WriteByte(EEPROM_ADDR_CONFIG + 2, config.lai_frac);
    if (ret != 0) return ret;
    
    ret = EEPROM_WriteWord(EEPROM_ADDR_CONFIG + 4, config.tempThresholdHigh);
    if (ret != 0) return ret;
    
    ret = EEPROM_WriteWord(EEPROM_ADDR_CONFIG + 6, config.tempThresholdLow);
    if (ret != 0) return ret;
    
    ret = EEPROM_WriteByte(EEPROM_ADDR_CONFIG + 8, config.humidityThresholdHigh);
    if (ret != 0) return ret;
    
    return 0;
}

uint8_t EEPROM_LoadConfig(void)
{
    EEPROM_Config_t config;
    uint8_t ret;
    uint16_t temp;
    uint8_t byte;
    
    if (!EEPROM_CheckValid())
    {
        EEPROM_Format();
        EEPROM_SaveConfig();
        return 0;
    }
    
    ret = EEPROM_ReadByte(EEPROM_ADDR_CONFIG, &byte);
    if (ret != 0) return ret;
    config.cropType = byte;
    
    ret = EEPROM_ReadByte(EEPROM_ADDR_CONFIG + 1, &byte);
    if (ret != 0) return ret;
    config.lai_int = byte;
    
    ret = EEPROM_ReadByte(EEPROM_ADDR_CONFIG + 2, &byte);
    if (ret != 0) return ret;
    config.lai_frac = byte;
    
    ret = EEPROM_ReadWord(EEPROM_ADDR_CONFIG + 4, &temp);
    if (ret != 0) return ret;
    config.tempThresholdHigh = temp;
    
    ret = EEPROM_ReadWord(EEPROM_ADDR_CONFIG + 6, &temp);
    if (ret != 0) return ret;
    config.tempThresholdLow = temp;
    
    ret = EEPROM_ReadByte(EEPROM_ADDR_CONFIG + 8, &byte);
    if (ret != 0) return ret;
    config.humidityThresholdHigh = byte;
    
    if (config.cropType < CROP_MAX)
        g_SystemConfig.cropType = (CropType_t)config.cropType;
    
    g_SystemConfig.lai = (float)config.lai_int + (float)config.lai_frac / 100.0f;
    g_SystemConfig.tempThresholdHigh = config.tempThresholdHigh;
    g_SystemConfig.tempThresholdLow = config.tempThresholdLow;
    g_SystemConfig.humidityThresholdHigh = config.humidityThresholdHigh;
    
    return 0;
}

uint8_t EEPROM_SaveHourlyLog(uint8_t hour, uint32_t amount, float efficiency)
{
    uint8_t addr;
    uint8_t ret;
    
    if (hour >= MAX_HOUR_LOGS) return 1;
    
    addr = EEPROM_ADDR_HOUR_LOG + hour * 12;
    
    ret = EEPROM_WriteDword(addr, 0);
    if (ret != 0) return ret;
    
    ret = EEPROM_WriteDword(addr + 4, amount);
    if (ret != 0) return ret;
    
    ret = EEPROM_WriteFloat(addr + 8, efficiency);
    if (ret != 0) return ret;
    
    return 0;
}

uint8_t EEPROM_LoadHourlyLog(uint8_t hour, HourlyLog_t* log)
{
    uint8_t addr;
    uint8_t ret;
    
    if (hour >= MAX_HOUR_LOGS || log == NULL) return 1;
    
    addr = EEPROM_ADDR_HOUR_LOG + hour * 12;
    
    ret = EEPROM_ReadDword(addr, &log->timestamp);
    if (ret != 0) return ret;
    
    ret = EEPROM_ReadDword(addr + 4, &log->releaseAmount);
    if (ret != 0) return ret;
    
    ret = EEPROM_ReadFloat(addr + 8, &log->efficiency);
    if (ret != 0) return ret;
    
    return 0;
}

uint8_t EEPROM_SaveDailyLog(uint8_t index, DailyLog_t* log)
{
    uint8_t addr;
    uint8_t ret;
    
    if (index >= MAX_DAILY_LOGS || log == NULL) return 1;
    
    addr = EEPROM_ADDR_DAILY_LOG + index * 12;
    
    ret = EEPROM_WriteByte(addr, log->day);
    if (ret != 0) return ret;
    
    ret = EEPROM_WriteByte(addr + 1, log->month);
    if (ret != 0) return ret;
    
    ret = EEPROM_WriteWord(addr + 2, log->year);
    if (ret != 0) return ret;
    
    ret = EEPROM_WriteDword(addr + 4, log->totalRelease);
    if (ret != 0) return ret;
    
    ret = EEPROM_WriteFloat(addr + 8, log->avgEfficiency);
    if (ret != 0) return ret;
    
    return 0;
}

uint8_t EEPROM_LoadDailyLog(uint8_t index, DailyLog_t* log)
{
    uint8_t addr;
    uint8_t ret;
    uint8_t byte;
    uint16_t word;
    
    if (index >= MAX_DAILY_LOGS || log == NULL) return 1;
    
    addr = EEPROM_ADDR_DAILY_LOG + index * 12;
    
    ret = EEPROM_ReadByte(addr, &byte);
    if (ret != 0) return ret;
    log->day = byte;
    
    ret = EEPROM_ReadByte(addr + 1, &byte);
    if (ret != 0) return ret;
    log->month = byte;
    
    ret = EEPROM_ReadWord(addr + 2, &word);
    if (ret != 0) return ret;
    log->year = word;
    
    ret = EEPROM_ReadDword(addr + 4, &log->totalRelease);
    if (ret != 0) return ret;
    
    ret = EEPROM_ReadFloat(addr + 8, &log->avgEfficiency);
    if (ret != 0) return ret;
    
    return 0;
}

uint8_t EEPROM_SaveTotalAmount(uint32_t total)
{
    return EEPROM_WriteDword(EEPROM_ADDR_TOTAL, total);
}

uint8_t EEPROM_LoadTotalAmount(uint32_t* total)
{
    uint8_t ret;
    
    if (total == NULL) return 1;
    
    ret = EEPROM_ReadDword(EEPROM_ADDR_TOTAL, total);
    if (ret != 0)
    {
        *total = 0;
    }
    
    return ret;
}

uint8_t EEPROM_SaveRTCTime(DateTime_t* datetime)
{
    uint8_t ret;
    uint8_t checksum = 0;
    uint8_t i;
    
    if (datetime == NULL) return 1;
    
    ret = EEPROM_WriteByte(EEPROM_ADDR_RTC_SAVE, datetime->second);
    if (ret != 0) return ret;
    
    ret = EEPROM_WriteByte(EEPROM_ADDR_RTC_SAVE + 1, datetime->minute);
    if (ret != 0) return ret;
    
    ret = EEPROM_WriteByte(EEPROM_ADDR_RTC_SAVE + 2, datetime->hour);
    if (ret != 0) return ret;
    
    ret = EEPROM_WriteByte(EEPROM_ADDR_RTC_SAVE + 3, datetime->day);
    if (ret != 0) return ret;
    
    ret = EEPROM_WriteByte(EEPROM_ADDR_RTC_SAVE + 4, datetime->month);
    if (ret != 0) return ret;
    
    ret = EEPROM_WriteWord(EEPROM_ADDR_RTC_SAVE + 5, datetime->year);
    if (ret != 0) return ret;
    
    ret = EEPROM_WriteByte(EEPROM_ADDR_RTC_SAVE + 7, datetime->weekDay);
    if (ret != 0) return ret;
    
    checksum = datetime->second ^ datetime->minute ^ datetime->hour;
    checksum ^= datetime->day ^ datetime->month ^ (datetime->year & 0xFF);
    checksum ^= (datetime->year >> 8) ^ datetime->weekDay;
    
    ret = EEPROM_WriteByte(EEPROM_ADDR_RTC_SAVE + 8, checksum);
    if (ret != 0) return ret;
    
    return 0;
}

uint8_t EEPROM_LoadRTCTime(DateTime_t* datetime)
{
    uint8_t ret;
    uint8_t byte;
    uint16_t word;
    uint8_t checksumRead = 0;
    uint8_t checksumCalc = 0;
    
    if (datetime == NULL) return 1;
    
    ret = EEPROM_ReadByte(EEPROM_ADDR_RTC_SAVE, &byte);
    if (ret != 0) return ret;
    datetime->second = byte;
    
    ret = EEPROM_ReadByte(EEPROM_ADDR_RTC_SAVE + 1, &byte);
    if (ret != 0) return ret;
    datetime->minute = byte;
    
    ret = EEPROM_ReadByte(EEPROM_ADDR_RTC_SAVE + 2, &byte);
    if (ret != 0) return ret;
    datetime->hour = byte;
    
    ret = EEPROM_ReadByte(EEPROM_ADDR_RTC_SAVE + 3, &byte);
    if (ret != 0) return ret;
    datetime->day = byte;
    
    ret = EEPROM_ReadByte(EEPROM_ADDR_RTC_SAVE + 4, &byte);
    if (ret != 0) return ret;
    datetime->month = byte;
    
    ret = EEPROM_ReadWord(EEPROM_ADDR_RTC_SAVE + 5, &word);
    if (ret != 0) return ret;
    datetime->year = word;
    
    ret = EEPROM_ReadByte(EEPROM_ADDR_RTC_SAVE + 7, &byte);
    if (ret != 0) return ret;
    datetime->weekDay = byte;
    
    ret = EEPROM_ReadByte(EEPROM_ADDR_RTC_SAVE + 8, &checksumRead);
    if (ret != 0) return ret;
    
    checksumCalc = datetime->second ^ datetime->minute ^ datetime->hour;
    checksumCalc ^= datetime->day ^ datetime->month ^ (datetime->year & 0xFF);
    checksumCalc ^= (datetime->year >> 8) ^ datetime->weekDay;
    
    if (checksumRead != checksumCalc)
    {
        return 2;
    }
    
    return 0;
}
