#ifndef __PHOTOSYNTHESIS_H
#define __PHOTOSYNTHESIS_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f10x.h"
#include "config.h"

typedef struct {
    float Pmax;
    float alpha;
    float theta;
    float Rd;
    float CO2_compensation;
    float CO2_saturation_max;
    float light_saturation;
    float temp_opt;
    float temp_coeff;
} CropParams_t;

typedef struct {
    float net_photosynthesis;
    float co2_saturation_point;
    float light_use_efficiency;
    float stomatal_conductance;
    float co2_absorption_rate;
} PhotoResult_t;

extern const CropParams_t Crop_Table[CROP_MAX];

void Photosynthesis_Init(void);
uint8_t Photosynthesis_Calculate(CropType_t crop, float light_lux, float temperature, 
                                  float lai, float co2_current, PhotoResult_t* result);
uint16_t Calculate_Optimal_CO2_Target(CropType_t crop, float light_lux, float temperature, float lai);
float Calculate_Efficiency(uint16_t co2_released, uint16_t co2_consumed, float light_lux);

float Calculate_Plant_CO2_Absorption_Rate(CropType_t crop, float light_lux, float temperature, 
                                             float lai, float co2_current, float greenhouse_volume);
uint32_t Calculate_Plant_CO2_Absorbed_Amount(float absorption_rate, uint32_t time_ms);

#ifdef __cplusplus
}
#endif

#endif
