#include "photosynthesis.h"
#include <math.h>

const CropParams_t Crop_Table[CROP_MAX] = {
    [CROP_TOMATO] = {
        .Pmax = 25.0f,
        .alpha = 0.05f,
        .theta = 0.7f,
        .Rd = 2.0f,
        .CO2_compensation = 50.0f,
        .CO2_saturation_max = 1500.0f,
        .light_saturation = 1200.0f,
        .temp_opt = 25.0f,
        .temp_coeff = 0.05f
    },
    [CROP_CUCUMBER] = {
        .Pmax = 22.0f,
        .alpha = 0.045f,
        .theta = 0.75f,
        .Rd = 1.8f,
        .CO2_compensation = 45.0f,
        .CO2_saturation_max = 1200.0f,
        .light_saturation = 1000.0f,
        .temp_opt = 28.0f,
        .temp_coeff = 0.06f
    },
    [CROP_PEPPER] = {
        .Pmax = 20.0f,
        .alpha = 0.04f,
        .theta = 0.8f,
        .Rd = 1.5f,
        .CO2_compensation = 55.0f,
        .CO2_saturation_max = 1300.0f,
        .light_saturation = 1100.0f,
        .temp_opt = 26.0f,
        .temp_coeff = 0.055f
    },
    [CROP_LETTUCE] = {
        .Pmax = 18.0f,
        .alpha = 0.035f,
        .theta = 0.85f,
        .Rd = 1.2f,
        .CO2_compensation = 40.0f,
        .CO2_saturation_max = 1000.0f,
        .light_saturation = 800.0f,
        .temp_opt = 22.0f,
        .temp_coeff = 0.045f
    }
};

static float Limit_Value(float value, float min, float max)
{
    if (value < min) return min;
    if (value > max) return max;
    return value;
}

static float Calculate_Temp_Factor(float temp, float temp_opt, float temp_coeff)
{
    float delta = fabs(temp - temp_opt);
    float factor = 1.0f - temp_coeff * delta * delta;
    return Limit_Value(factor, 0.1f, 1.0f);
}

static float Calculate_Light_Response(float par, float Pmax, float alpha, float theta, float Rd)
{
    float numerator, denominator;
    float Pg;
    
    if (par <= 0.0f) return -Rd;
    
    numerator = alpha * par + Pmax - sqrtf(powf(alpha * par + Pmax, 2.0f) - 4.0f * theta * alpha * par * Pmax);
    denominator = 2.0f * theta;
    
    Pg = numerator / denominator;
    
    return Pg - Rd;
}

static float Calculate_CO2_Response(float co2, float co2_comp, float co2_sat_max, float Pmax_light)
{
    float co2_factor;
    
    if (co2 <= co2_comp) return 0.0f;
    
    co2_factor = (co2 - co2_comp) / (co2_sat_max - co2_comp);
    co2_factor = Limit_Value(co2_factor, 0.0f, 1.0f);
    
    return Pmax_light * co2_factor;
}

void Photosynthesis_Init(void)
{
}

uint8_t Photosynthesis_Calculate(CropType_t crop, float light_lux, float temperature, 
                                  float lai, float co2_current, PhotoResult_t* result)
{
    CropParams_t params;
    float par, temp_factor, Pmax_eff;
    float Pn_light, Pn_co2;
    float lai_factor;
    
    if (crop >= CROP_MAX || result == NULL)
        return 1;
    
    params = Crop_Table[crop];
    
    par = light_lux * 0.018f;
    
    lai_factor = 1.0f - expf(-0.6f * lai);
    lai_factor = Limit_Value(lai_factor, 0.1f, 1.0f);
    
    temp_factor = Calculate_Temp_Factor(temperature, params.temp_opt, params.temp_coeff);
    
    Pmax_eff = params.Pmax * lai_factor * temp_factor;
    
    Pn_light = Calculate_Light_Response(par, Pmax_eff, params.alpha, params.theta, params.Rd);
    
    if (Pn_light <= 0)
    {
        result->net_photosynthesis = Pn_light;
        result->co2_saturation_point = params.CO2_compensation;
        result->light_use_efficiency = 0.0f;
        result->stomatal_conductance = 0.05f;
        return 0;
    }
    
    Pn_co2 = Calculate_CO2_Response(co2_current, params.CO2_compensation, 
                                     params.CO2_saturation_max, Pn_light);
    
    result->net_photosynthesis = Pn_co2;
    
    result->co2_saturation_point = params.CO2_compensation + 
        (params.CO2_saturation_max - params.CO2_compensation) * 
        (Pn_light / params.Pmax);
    
    if (par > 0)
        result->light_use_efficiency = Pn_co2 / par * 100.0f;
    else
        result->light_use_efficiency = 0.0f;
    
    if (co2_current > 0)
        result->stomatal_conductance = 0.1f + 0.9f * (co2_current / params.CO2_saturation_max);
    else
        result->stomatal_conductance = 0.1f;
    
    result->co2_saturation_point = Limit_Value(result->co2_saturation_point, 
                                                 400.0f, params.CO2_saturation_max);
    
    if (Pn_co2 > 0)
    {
        result->co2_absorption_rate = Pn_co2 * lai_factor;
    }
    else
    {
        result->co2_absorption_rate = 0.0f;
    }
    
    return 0;
}

uint16_t Calculate_Optimal_CO2_Target(CropType_t crop, float light_lux, float temperature, float lai)
{
    CropParams_t params;
    float par, temp_factor, lai_factor;
    float light_ratio;
    float target_co2;
    float min_target = 600.0f;
    float max_target;
    
    if (crop >= CROP_MAX)
        return 800;
    
    params = Crop_Table[crop];
    max_target = params.CO2_saturation_max * 0.8f;
    
    if (light_lux < 50.0f)
    {
        return (uint16_t)min_target;
    }
    
    par = light_lux * 0.018f;
    
    lai_factor = 1.0f - expf(-0.6f * lai);
    lai_factor = Limit_Value(lai_factor, 0.3f, 1.0f);
    
    temp_factor = Calculate_Temp_Factor(temperature, params.temp_opt, params.temp_coeff);
    
    light_ratio = par / params.light_saturation;
    light_ratio = Limit_Value(light_ratio, 0.0f, 1.0f);
    
    target_co2 = min_target + (max_target - min_target) * light_ratio * lai_factor * temp_factor;
    
    target_co2 = Limit_Value(target_co2, min_target, max_target);
    
    return (uint16_t)target_co2;
}

float Calculate_Efficiency(uint16_t co2_released, uint16_t co2_consumed, float light_lux)
{
    float efficiency;
    float light_factor;
    
    if (co2_released == 0)
        return 0.0f;
    
    if (light_lux < 100.0f)
        light_factor = 0.1f;
    else if (light_lux > 1000.0f)
        light_factor = 1.0f;
    else
        light_factor = (light_lux - 100.0f) / 900.0f;
    
    efficiency = (float)co2_consumed / (float)co2_released * 100.0f;
    efficiency = efficiency * light_factor;
    
    efficiency = Limit_Value(efficiency, 0.0f, 100.0f);
    
    return efficiency;
}

float Calculate_Plant_CO2_Absorption_Rate(CropType_t crop, float light_lux, float temperature, 
                                             float lai, float co2_current, float greenhouse_volume)
{
    CropParams_t params;
    float par, temp_factor, lai_factor;
    float Pmax_eff, Pn_light, Pn_co2;
    float co2_absorption_rate;
    
    if (crop >= CROP_MAX || greenhouse_volume <= 0.0f)
        return 0.0f;
    
    params = Crop_Table[crop];
    
    if (light_lux < NIGHT_MODE_LIGHT_THRESHOLD)
    {
        return 0.0f;
    }
    
    par = light_lux * 0.018f;
    
    lai_factor = 1.0f - expf(-0.6f * lai);
    lai_factor = Limit_Value(lai_factor, 0.1f, 1.0f);
    
    temp_factor = Calculate_Temp_Factor(temperature, params.temp_opt, params.temp_coeff);
    
    Pmax_eff = params.Pmax * lai_factor * temp_factor;
    
    Pn_light = Calculate_Light_Response(par, Pmax_eff, params.alpha, params.theta, params.Rd);
    
    if (Pn_light <= 0)
    {
        return 0.0f;
    }
    
    Pn_co2 = Calculate_CO2_Response(co2_current, params.CO2_compensation, 
                                     params.CO2_saturation_max, Pn_light);
    
    if (Pn_co2 <= 0)
    {
        return 0.0f;
    }
    
    co2_absorption_rate = Pn_co2 * lai_factor * CO2_PLANT_ABSORPTION_FACTOR / greenhouse_volume;
    
    return Limit_Value(co2_absorption_rate, 0.0f, 10.0f);
}

uint32_t Calculate_Plant_CO2_Absorbed_Amount(float absorption_rate, uint32_t time_ms)
{
    float time_seconds = (float)time_ms / 1000.0f;
    float amount = absorption_rate * time_seconds;
    
    if (amount < 0.0f)
        amount = 0.0f;
    
    return (uint32_t)amount;
}
