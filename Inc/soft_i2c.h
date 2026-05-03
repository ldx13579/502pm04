#ifndef __SOFT_I2C_H
#define __SOFT_I2C_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f10x.h"
#include "gpio_config.h"

typedef struct {
    GPIO_TypeDef* SCL_Port;
    uint16_t SCL_Pin;
    GPIO_TypeDef* SDA_Port;
    uint16_t SDA_Pin;
} I2C_Dev_t;

extern I2C_Dev_t BH1750_I2C;
extern I2C_Dev_t EEPROM_I2C;

void I2C_Init(I2C_Dev_t* dev);
void I2C_Start(I2C_Dev_t* dev);
void I2C_Stop(I2C_Dev_t* dev);
uint8_t I2C_WaitAck(I2C_Dev_t* dev);
void I2C_Ack(I2C_Dev_t* dev);
void I2C_Nack(I2C_Dev_t* dev);
void I2C_WriteByte(I2C_Dev_t* dev, uint8_t byte);
uint8_t I2C_ReadByte(I2C_Dev_t* dev, uint8_t ack);

uint8_t I2C_Write(I2C_Dev_t* dev, uint8_t addr, uint8_t reg, uint8_t data);
uint8_t I2C_Read(I2C_Dev_t* dev, uint8_t addr, uint8_t reg, uint8_t* data, uint8_t len);
uint8_t I2C_WriteMulti(I2C_Dev_t* dev, uint8_t addr, uint8_t reg, uint8_t* data, uint8_t len);

#ifdef __cplusplus
}
#endif

#endif
