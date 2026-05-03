#ifndef __DHT22_H
#define __DHT22_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f10x.h"
#include "gpio_config.h"

typedef struct {
    float humidity;
    float temperature;
} DHT22_Data_t;

void DHT22_Init(void);
uint8_t DHT22_Read(DHT22_Data_t* data);

#ifdef __cplusplus
}
#endif

#endif
