#include "soft_i2c.h"

I2C_Dev_t BH1750_I2C = {
    .SCL_Port = BH1750_SCL_PORT,
    .SCL_Pin = BH1750_SCL_PIN,
    .SDA_Port = BH1750_SDA_PORT,
    .SDA_Pin = BH1750_SDA_PIN
};

I2C_Dev_t EEPROM_I2C = {
    .SCL_Port = EEPROM_SCL_PORT,
    .SCL_Pin = EEPROM_SCL_PIN,
    .SDA_Port = EEPROM_SDA_PORT,
    .SDA_Pin = EEPROM_SDA_PIN
};

static void I2C_Delay(void)
{
    Delay_us(5);
}

void I2C_Init(I2C_Dev_t* dev)
{
    GPIO_SetBits(dev->SCL_Port, dev->SCL_Pin);
    GPIO_SetBits(dev->SDA_Port, dev->SDA_Pin);
}

void I2C_Start(I2C_Dev_t* dev)
{
    GPIO_SetBits(dev->SDA_Port, dev->SDA_Pin);
    GPIO_SetBits(dev->SCL_Port, dev->SCL_Pin);
    I2C_Delay();
    GPIO_ResetBits(dev->SDA_Port, dev->SDA_Pin);
    I2C_Delay();
    GPIO_ResetBits(dev->SCL_Port, dev->SCL_Pin);
}

void I2C_Stop(I2C_Dev_t* dev)
{
    GPIO_ResetBits(dev->SDA_Port, dev->SDA_Pin);
    I2C_Delay();
    GPIO_SetBits(dev->SCL_Port, dev->SCL_Pin);
    I2C_Delay();
    GPIO_SetBits(dev->SDA_Port, dev->SDA_Pin);
    I2C_Delay();
}

uint8_t I2C_WaitAck(I2C_Dev_t* dev)
{
    uint8_t timeout = 0;
    
    GPIO_SetBits(dev->SDA_Port, dev->SDA_Pin);
    I2C_Delay();
    GPIO_SetBits(dev->SCL_Port, dev->SCL_Pin);
    I2C_Delay();
    
    while (GPIO_ReadInputDataBit(dev->SDA_Port, dev->SDA_Pin))
    {
        timeout++;
        if (timeout > 255)
        {
            I2C_Stop(dev);
            return 1;
        }
    }
    GPIO_ResetBits(dev->SCL_Port, dev->SCL_Pin);
    return 0;
}

void I2C_Ack(I2C_Dev_t* dev)
{
    GPIO_ResetBits(dev->SDA_Port, dev->SDA_Pin);
    I2C_Delay();
    GPIO_SetBits(dev->SCL_Port, dev->SCL_Pin);
    I2C_Delay();
    GPIO_ResetBits(dev->SCL_Port, dev->SCL_Pin);
}

void I2C_Nack(I2C_Dev_t* dev)
{
    GPIO_SetBits(dev->SDA_Port, dev->SDA_Pin);
    I2C_Delay();
    GPIO_SetBits(dev->SCL_Port, dev->SCL_Pin);
    I2C_Delay();
    GPIO_ResetBits(dev->SCL_Port, dev->SCL_Pin);
}

void I2C_WriteByte(I2C_Dev_t* dev, uint8_t byte)
{
    uint8_t i;
    
    for (i = 0; i < 8; i++)
    {
        if (byte & 0x80)
            GPIO_SetBits(dev->SDA_Port, dev->SDA_Pin);
        else
            GPIO_ResetBits(dev->SDA_Port, dev->SDA_Pin);
        
        byte <<= 1;
        I2C_Delay();
        GPIO_SetBits(dev->SCL_Port, dev->SCL_Pin);
        I2C_Delay();
        GPIO_ResetBits(dev->SCL_Port, dev->SCL_Pin);
    }
}

uint8_t I2C_ReadByte(I2C_Dev_t* dev, uint8_t ack)
{
    uint8_t i, data = 0;
    
    GPIO_SetBits(dev->SDA_Port, dev->SDA_Pin);
    
    for (i = 0; i < 8; i++)
    {
        data <<= 1;
        GPIO_SetBits(dev->SCL_Port, dev->SCL_Pin);
        I2C_Delay();
        
        if (GPIO_ReadInputDataBit(dev->SDA_Port, dev->SDA_Pin))
            data |= 0x01;
        
        GPIO_ResetBits(dev->SCL_Port, dev->SCL_Pin);
        I2C_Delay();
    }
    
    if (ack)
        I2C_Ack(dev);
    else
        I2C_Nack(dev);
    
    return data;
}

uint8_t I2C_Write(I2C_Dev_t* dev, uint8_t addr, uint8_t reg, uint8_t data)
{
    I2C_Start(dev);
    I2C_WriteByte(dev, addr);
    if (I2C_WaitAck(dev)) return 1;
    
    I2C_WriteByte(dev, reg);
    if (I2C_WaitAck(dev)) return 1;
    
    I2C_WriteByte(dev, data);
    if (I2C_WaitAck(dev)) return 1;
    
    I2C_Stop(dev);
    return 0;
}

uint8_t I2C_WriteMulti(I2C_Dev_t* dev, uint8_t addr, uint8_t reg, uint8_t* data, uint8_t len)
{
    uint8_t i;
    
    I2C_Start(dev);
    I2C_WriteByte(dev, addr);
    if (I2C_WaitAck(dev)) return 1;
    
    I2C_WriteByte(dev, reg);
    if (I2C_WaitAck(dev)) return 1;
    
    for (i = 0; i < len; i++)
    {
        I2C_WriteByte(dev, data[i]);
        if (I2C_WaitAck(dev)) return 1;
    }
    
    I2C_Stop(dev);
    return 0;
}

uint8_t I2C_Read(I2C_Dev_t* dev, uint8_t addr, uint8_t reg, uint8_t* data, uint8_t len)
{
    uint8_t i;
    
    I2C_Start(dev);
    I2C_WriteByte(dev, addr);
    if (I2C_WaitAck(dev)) return 1;
    
    I2C_WriteByte(dev, reg);
    if (I2C_WaitAck(dev)) return 1;
    
    I2C_Start(dev);
    I2C_WriteByte(dev, addr | 0x01);
    if (I2C_WaitAck(dev)) return 1;
    
    for (i = 0; i < len; i++)
    {
        if (i == len - 1)
            data[i] = I2C_ReadByte(dev, 0);
        else
            data[i] = I2C_ReadByte(dev, 1);
    }
    
    I2C_Stop(dev);
    return 0;
}
