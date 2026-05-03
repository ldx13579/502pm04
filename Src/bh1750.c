#include "bh1750.h"

uint8_t BH1750_WriteCmd(uint8_t cmd)
{
    I2C_Start(&BH1750_I2C);
    I2C_WriteByte(&BH1750_I2C, BH1750_ADDR_WRITE);
    if (I2C_WaitAck(&BH1750_I2C)) return 1;
    
    I2C_WriteByte(&BH1750_I2C, cmd);
    if (I2C_WaitAck(&BH1750_I2C)) return 1;
    
    I2C_Stop(&BH1750_I2C);
    return 0;
}

uint8_t BH1750_Init(void)
{
    I2C_Init(&BH1750_I2C);
    
    if (BH1750_WriteCmd(BH1750_POWER_ON)) return 1;
    Delay_ms(10);
    
    if (BH1750_WriteCmd(BH1750_RESET)) return 1;
    Delay_ms(10);
    
    if (BH1750_WriteCmd(BH1750_CONT_HIGH_RES)) return 1;
    Delay_ms(180);
    
    return 0;
}

uint8_t BH1750_ReadLight(float* lux)
{
    uint8_t data[2];
    uint16_t raw;
    
    I2C_Start(&BH1750_I2C);
    I2C_WriteByte(&BH1750_I2C, BH1750_ADDR_READ);
    if (I2C_WaitAck(&BH1750_I2C)) return 1;
    
    data[0] = I2C_ReadByte(&BH1750_I2C, 1);
    data[1] = I2C_ReadByte(&BH1750_I2C, 0);
    
    I2C_Stop(&BH1750_I2C);
    
    raw = (data[0] << 8) | data[1];
    *lux = (float)raw / 1.2f;
    
    return 0;
}
