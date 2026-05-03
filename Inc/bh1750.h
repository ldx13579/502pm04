#ifndef __BH1750_H
#define __BH1750_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f10x.h"
#include "soft_i2c.h"

#define BH1750_ADDR_WRITE        0x46
#define BH1750_ADDR_READ         0x47

#define BH1750_POWER_DOWN        0x00
#define BH1750_POWER_ON          0x01
#define BH1750_RESET             0x07
#define BH1750_CONT_HIGH_RES     0x10
#define BH1750_CONT_HIGH_RES2    0x11
#define BH1750_CONT_LOW_RES      0x13
#define BH1750_ONE_HIGH_RES      0x20
#define BH1750_ONE_HIGH_RES2     0x21
#define BH1750_ONE_LOW_RES       0x23

uint8_t BH1750_Init(void);
uint8_t BH1750_ReadLight(float* lux);
uint8_t BH1750_WriteCmd(uint8_t cmd);

#ifdef __cplusplus
}
#endif

#endif
