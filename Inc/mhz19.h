#ifndef __MHZ19_H
#define __MHZ19_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f10x.h"

typedef struct {
    uint16_t co2;
    int8_t temperature;
    uint8_t status;
} MH_Z19_Data_t;

void MH_Z19_Init(void);
uint8_t MH_Z19_Read(MH_Z19_Data_t* data);
void MH_Z19_SendCmd(uint8_t* cmd, uint8_t len);
void MH_Z19_CalibrateZero(void);
void MH_Z19_CalibrateSpan(uint16_t span);
void MH_Z19_SetAutoCalibration(uint8_t enable);

#ifdef __cplusplus
}
#endif

#endif
