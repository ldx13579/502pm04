#include "dht22.h"

static void DHT22_SetOutput(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    GPIO_InitStructure.GPIO_Pin = DHT22_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(DHT22_PORT, &GPIO_InitStructure);
}

static void DHT22_SetInput(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    GPIO_InitStructure.GPIO_Pin = DHT22_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(DHT22_PORT, &GPIO_InitStructure);
}

static uint8_t DHT22_ReadBit(void)
{
    uint8_t retry = 0;
    
    while (GPIO_ReadInputDataBit(DHT22_PORT, DHT22_PIN) == Bit_RESET && retry < 100)
    {
        retry++;
        Delay_us(1);
    }
    
    retry = 0;
    while (GPIO_ReadInputDataBit(DHT22_PORT, DHT22_PIN) == Bit_SET && retry < 100)
    {
        retry++;
        Delay_us(1);
    }
    
    Delay_us(30);
    
    if (GPIO_ReadInputDataBit(DHT22_PORT, DHT22_PIN) == Bit_SET)
        return 1;
    else
        return 0;
}

static uint8_t DHT22_ReadByte(void)
{
    uint8_t i, byte = 0;
    
    for (i = 0; i < 8; i++)
    {
        byte <<= 1;
        byte |= DHT22_ReadBit();
    }
    
    return byte;
}

void DHT22_Init(void)
{
    DHT22_SetOutput();
    GPIO_SetBits(DHT22_PORT, DHT22_PIN);
}

uint8_t DHT22_Read(DHT22_Data_t* data)
{
    uint8_t buf[5];
    uint8_t checksum;
    uint16_t humidity_raw, temp_raw;
    uint8_t retry;
    
    DHT22_SetOutput();
    GPIO_ResetBits(DHT22_PORT, DHT22_PIN);
    Delay_ms(18);
    
    GPIO_SetBits(DHT22_PORT, DHT22_PIN);
    Delay_us(30);
    
    DHT22_SetInput();
    Delay_us(10);
    
    retry = 0;
    while (GPIO_ReadInputDataBit(DHT22_PORT, DHT22_PIN) == Bit_SET && retry < 200)
    {
        retry++;
        Delay_us(1);
    }
    if (retry >= 200) return 1;
    
    retry = 0;
    while (GPIO_ReadInputDataBit(DHT22_PORT, DHT22_PIN) == Bit_RESET && retry < 200)
    {
        retry++;
        Delay_us(1);
    }
    if (retry >= 200) return 1;
    
    retry = 0;
    while (GPIO_ReadInputDataBit(DHT22_PORT, DHT22_PIN) == Bit_SET && retry < 200)
    {
        retry++;
        Delay_us(1);
    }
    if (retry >= 200) return 1;
    
    buf[0] = DHT22_ReadByte();
    buf[1] = DHT22_ReadByte();
    buf[2] = DHT22_ReadByte();
    buf[3] = DHT22_ReadByte();
    buf[4] = DHT22_ReadByte();
    
    checksum = buf[0] + buf[1] + buf[2] + buf[3];
    if (checksum != buf[4])
        return 2;
    
    humidity_raw = (buf[0] << 8) | buf[1];
    temp_raw = (buf[2] << 8) | buf[3];
    
    if (temp_raw & 0x8000)
    {
        temp_raw &= 0x7FFF;
        data->temperature = -(float)temp_raw / 10.0f;
    }
    else
    {
        data->temperature = (float)temp_raw / 10.0f;
    }
    
    data->humidity = (float)humidity_raw / 10.0f;
    
    return 0;
}
