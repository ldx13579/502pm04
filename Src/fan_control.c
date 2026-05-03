#include "fan_control.h"
#include "config.h"
#include <string.h>

Fan_Control_Handle_t g_Fan_Control_Handle;
extern uint32_t uwTick;

void Fan_Control_Init(void)
{
    uint8_t i;
    
    memset(&g_Fan_Control_Handle, 0, sizeof(Fan_Control_Handle_t));
    
    g_Fan_Control_Handle.enabled = 0;
    g_Fan_Control_Handle.autoMode = 1;
    g_Fan_Control_Handle.cycleMode = 0;
    
    for (i = 0; i < FAN_COUNT; i++)
    {
        g_Fan_Control_Handle.fans[i].id = i;
        g_Fan_Control_Handle.fans[i].location = (Fan_Location_t)i;
        g_Fan_Control_Handle.fans[i].state = FAN_STATE_IDLE;
        
        g_Fan_Control_Handle.fans[i].targetAngle = FAN_ANGLE_DEFAULT;
        g_Fan_Control_Handle.fans[i].currentAngle = FAN_ANGLE_DEFAULT;
        
        g_Fan_Control_Handle.fans[i].targetSpeed = FAN_SPEED_DEFAULT;
        g_Fan_Control_Handle.fans[i].currentSpeed = 0;
        
        g_Fan_Control_Handle.fans[i].enabled = 0;
        g_Fan_Control_Handle.fans[i].autoAdjust = 1;
        g_Fan_Control_Handle.fans[i].isRunning = 0;
        
        g_Fan_Control_Handle.fans[i].cycleStartAngle = FAN_ANGLE_MIN;
        g_Fan_Control_Handle.fans[i].cycleEndAngle = FAN_ANGLE_MAX;
        g_Fan_Control_Handle.fans[i].cycleDirection = FAN_DIR_CLOCKWISE;
    }
    
    g_Fan_Control_Handle.optimalAngle = FAN_ANGLE_DEFAULT;
    g_Fan_Control_Handle.circulationActive = 0;
    g_Fan_Control_Handle.needAdjustment = 0;
    g_Fan_Control_Handle.suggestedAngle = FAN_ANGLE_DEFAULT;
}

void Fan_Control_Enable(void)
{
    g_Fan_Control_Handle.enabled = 1;
}

void Fan_Control_Disable(void)
{
    g_Fan_Control_Handle.enabled = 0;
}

void Fan_Control_Configure(uint8_t autoMode, uint8_t cycleMode)
{
    g_Fan_Control_Handle.autoMode = autoMode;
    g_Fan_Control_Handle.cycleMode = cycleMode;
}

Fan_Status_t Fan_Unit_Enable(uint8_t fanId)
{
    if (fanId >= FAN_COUNT)
    {
        return FAN_ERROR;
    }
    
    g_Fan_Control_Handle.fans[fanId].enabled = 1;
    return FAN_OK;
}

Fan_Status_t Fan_Unit_Disable(uint8_t fanId)
{
    if (fanId >= FAN_COUNT)
    {
        return FAN_ERROR;
    }
    
    Fan_Unit_Stop(fanId);
    g_Fan_Control_Handle.fans[fanId].enabled = 0;
    
    return FAN_OK;
}

Fan_Status_t Fan_Unit_Start(uint8_t fanId, uint8_t speed)
{
    if (fanId >= FAN_COUNT)
    {
        return FAN_ERROR;
    }
    
    if (!g_Fan_Control_Handle.fans[fanId].enabled)
    {
        return FAN_ERROR;
    }
    
    if (speed > FAN_SPEED_MAX)
    {
        speed = FAN_SPEED_MAX;
    }
    
    g_Fan_Control_Handle.fans[fanId].targetSpeed = speed;
    g_Fan_Control_Handle.fans[fanId].currentSpeed = speed;
    g_Fan_Control_Handle.fans[fanId].isRunning = 1;
    g_Fan_Control_Handle.fans[fanId].state = FAN_STATE_ROTATING;
    
    return FAN_OK;
}

Fan_Status_t Fan_Unit_Stop(uint8_t fanId)
{
    if (fanId >= FAN_COUNT)
    {
        return FAN_ERROR;
    }
    
    g_Fan_Control_Handle.fans[fanId].targetSpeed = 0;
    g_Fan_Control_Handle.fans[fanId].currentSpeed = 0;
    g_Fan_Control_Handle.fans[fanId].isRunning = 0;
    g_Fan_Control_Handle.fans[fanId].state = FAN_STATE_IDLE;
    
    return FAN_OK;
}

Fan_Status_t Fan_Unit_SetSpeed(uint8_t fanId, uint8_t speed)
{
    if (fanId >= FAN_COUNT)
    {
        return FAN_ERROR;
    }
    
    if (!g_Fan_Control_Handle.fans[fanId].enabled)
    {
        return FAN_ERROR;
    }
    
    if (speed > FAN_SPEED_MAX)
    {
        speed = FAN_SPEED_MAX;
    }
    
    g_Fan_Control_Handle.fans[fanId].targetSpeed = speed;
    g_Fan_Control_Handle.fans[fanId].currentSpeed = speed;
    
    return FAN_OK;
}

Fan_Status_t Fan_Unit_SetAngle(uint8_t fanId, int16_t angle)
{
    if (fanId >= FAN_COUNT)
    {
        return FAN_ERROR;
    }
    
    if (!g_Fan_Control_Handle.fans[fanId].enabled)
    {
        return FAN_ERROR;
    }
    
    if (angle < FAN_ANGLE_MIN)
    {
        angle = FAN_ANGLE_MIN;
    }
    if (angle > FAN_ANGLE_MAX)
    {
        angle = FAN_ANGLE_MAX;
    }
    
    g_Fan_Control_Handle.fans[fanId].targetAngle = angle;
    g_Fan_Control_Handle.fans[fanId].currentAngle = angle;
    g_Fan_Control_Handle.fans[fanId].lastAdjustTime = uwTick;
    
    return FAN_OK;
}

int16_t Fan_Unit_GetCurrentAngle(uint8_t fanId)
{
    if (fanId >= FAN_COUNT)
    {
        return FAN_ANGLE_DEFAULT;
    }
    
    return g_Fan_Control_Handle.fans[fanId].currentAngle;
}

uint8_t Fan_Unit_GetCurrentSpeed(uint8_t fanId)
{
    if (fanId >= FAN_COUNT)
    {
        return 0;
    }
    
    return g_Fan_Control_Handle.fans[fanId].currentSpeed;
}

Fan_State_t Fan_Unit_GetState(uint8_t fanId)
{
    if (fanId >= FAN_COUNT)
    {
        return FAN_STATE_ERROR;
    }
    
    return g_Fan_Control_Handle.fans[fanId].state;
}

void Fan_Control_StartCirculation(void)
{
    if (!g_Fan_Control_Handle.enabled)
    {
        return;
    }
    
    g_Fan_Control_Handle.circulationActive = 1;
    g_Fan_Control_Handle.circulationStartTime = uwTick;
}

void Fan_Control_StopCirculation(void)
{
    g_Fan_Control_Handle.circulationActive = 0;
}

void Fan_Control_SetCirculationRange(int16_t startAngle, int16_t endAngle)
{
    uint8_t i;
    
    if (startAngle < FAN_ANGLE_MIN)
    {
        startAngle = FAN_ANGLE_MIN;
    }
    if (endAngle > FAN_ANGLE_MAX)
    {
        endAngle = FAN_ANGLE_MAX;
    }
    
    for (i = 0; i < FAN_COUNT; i++)
    {
        g_Fan_Control_Handle.fans[i].cycleStartAngle = startAngle;
        g_Fan_Control_Handle.fans[i].cycleEndAngle = endAngle;
    }
}

uint8_t Fan_Control_EvaluateDistribution(CO2_Distribution_Handle_t* distribution)
{
    if (distribution == NULL)
    {
        return 0;
    }
    
    if (distribution->distributionUniform)
    {
        g_Fan_Control_Handle.needAdjustment = 0;
        return 0;
    }
    
    if (CO2_Distribution_FindDeadZone(&g_Fan_Control_Handle.deadZone))
    {
        g_Fan_Control_Handle.suggestedAngle = Fan_Control_CalculateOptimalAngle(g_Fan_Control_Handle.deadZone);
        g_Fan_Control_Handle.needAdjustment = 1;
        return 1;
    }
    
    return 0;
}

int16_t Fan_Control_CalculateOptimalAngle(Sensor_Location_t deadZone)
{
    switch (deadZone)
    {
        case LOCATION_NW:
            return 45;
        case LOCATION_N:
            return 90;
        case LOCATION_NE:
            return 135;
        case LOCATION_W:
            return 0;
        case LOCATION_CENTER:
            return 90;
        case LOCATION_E:
            return 180;
        case LOCATION_SW:
            return 45;
        case LOCATION_S:
            return 90;
        case LOCATION_SE:
            return 135;
        default:
            return 90;
    }
}

void Fan_Control_AdjustForDeadZone(Sensor_Location_t deadZone)
{
    int16_t optimalAngle;
    uint8_t i;
    
    if (!g_Fan_Control_Handle.enabled || !g_Fan_Control_Handle.autoMode)
    {
        return;
    }
    
    optimalAngle = Fan_Control_CalculateOptimalAngle(deadZone);
    
    for (i = 0; i < FAN_COUNT; i++)
    {
        if (g_Fan_Control_Handle.fans[i].enabled && g_Fan_Control_Handle.fans[i].autoAdjust)
        {
            Fan_Unit_SetAngle(i, optimalAngle);
        }
    }
    
    g_Fan_Control_Handle.optimalAngle = (uint8_t)optimalAngle;
}

void Fan_Control_StartCycle(void)
{
    uint8_t i;
    
    if (!g_Fan_Control_Handle.enabled || !g_Fan_Control_Handle.cycleMode)
    {
        return;
    }
    
    for (i = 0; i < FAN_COUNT; i++)
    {
        if (g_Fan_Control_Handle.fans[i].enabled)
        {
            g_Fan_Control_Handle.fans[i].state = FAN_STATE_CYCLING;
            g_Fan_Control_Handle.fans[i].currentAngle = g_Fan_Control_Handle.fans[i].cycleStartAngle;
            g_Fan_Control_Handle.fans[i].cycleDirection = FAN_DIR_CLOCKWISE;
        }
    }
}

void Fan_Control_StepCycle(void)
{
    uint8_t i;
    
    for (i = 0; i < FAN_COUNT; i++)
    {
        if (g_Fan_Control_Handle.fans[i].enabled && 
            g_Fan_Control_Handle.fans[i].state == FAN_STATE_CYCLING)
        {
            int16_t step = FAN_ANGLE_STEP;
            
            if (g_Fan_Control_Handle.fans[i].cycleDirection == FAN_DIR_COUNTERCLOCKWISE)
            {
                step = -step;
            }
            
            g_Fan_Control_Handle.fans[i].currentAngle += step;
            
            if (g_Fan_Control_Handle.fans[i].currentAngle >= g_Fan_Control_Handle.fans[i].cycleEndAngle)
            {
                g_Fan_Control_Handle.fans[i].currentAngle = g_Fan_Control_Handle.fans[i].cycleEndAngle;
                g_Fan_Control_Handle.fans[i].cycleDirection = FAN_DIR_COUNTERCLOCKWISE;
            }
            else if (g_Fan_Control_Handle.fans[i].currentAngle <= g_Fan_Control_Handle.fans[i].cycleStartAngle)
            {
                g_Fan_Control_Handle.fans[i].currentAngle = g_Fan_Control_Handle.fans[i].cycleStartAngle;
                g_Fan_Control_Handle.fans[i].cycleDirection = FAN_DIR_CLOCKWISE;
            }
        }
    }
}

void Fan_Control_SuggestAdjustment(Sensor_Location_t deadZone)
{
    g_Fan_Control_Handle.suggestedAngle = Fan_Control_CalculateOptimalAngle(deadZone);
    g_Fan_Control_Handle.deadZone = deadZone;
    g_Fan_Control_Handle.needAdjustment = 1;
}

void Fan_Control_ExecuteAdjustment(void)
{
    uint8_t i;
    
    if (!g_Fan_Control_Handle.enabled || !g_Fan_Control_Handle.needAdjustment)
    {
        return;
    }
    
    for (i = 0; i < FAN_COUNT; i++)
    {
        if (g_Fan_Control_Handle.fans[i].enabled && g_Fan_Control_Handle.fans[i].autoAdjust)
        {
            Fan_Unit_SetAngle(i, g_Fan_Control_Handle.suggestedAngle);
        }
    }
    
    g_Fan_Control_Handle.optimalAngle = (uint8_t)g_Fan_Control_Handle.suggestedAngle;
    g_Fan_Control_Handle.needAdjustment = 0;
}

void Fan_Control_ConfirmAdjustment(void)
{
    g_Fan_Control_Handle.needAdjustment = 0;
}

void Fan_Control_Process(void)
{
    if (!g_Fan_Control_Handle.enabled)
    {
        return;
    }
    
    if (g_Fan_Control_Handle.cycleMode && g_Fan_Control_Handle.circulationActive)
    {
        if (uwTick - g_Fan_Control_Handle.lastUpdateTime > 1000)
        {
            Fan_Control_StepCycle();
            g_Fan_Control_Handle.lastUpdateTime = uwTick;
        }
    }
    
    if (g_Fan_Control_Handle.autoMode && g_Fan_Control_Handle.needAdjustment)
    {
        Fan_Control_ExecuteAdjustment();
    }
}

uint8_t Fan_Control_IsEnabled(void)
{
    return g_Fan_Control_Handle.enabled;
}

uint8_t Fan_Control_IsAutoMode(void)
{
    return g_Fan_Control_Handle.autoMode;
}

uint8_t Fan_Control_IsCirculating(void)
{
    return g_Fan_Control_Handle.circulationActive;
}

uint8_t Fan_Control_NeedAdjustment(void)
{
    return g_Fan_Control_Handle.needAdjustment;
}

int16_t Fan_Control_GetSuggestedAngle(void)
{
    return g_Fan_Control_Handle.suggestedAngle;
}

Sensor_Location_t Fan_Control_GetDetectedDeadZone(void)
{
    return g_Fan_Control_Handle.deadZone;
}

void Fan_Control_ResetAll(void)
{
    uint8_t i;
    
    for (i = 0; i < FAN_COUNT; i++)
    {
        Fan_Unit_Stop(i);
        Fan_Unit_SetAngle(i, FAN_ANGLE_DEFAULT);
    }
    
    g_Fan_Control_Handle.needAdjustment = 0;
    g_Fan_Control_Handle.circulationActive = 0;
}

void Fan_Control_HomeAll(void)
{
    uint8_t i;
    
    for (i = 0; i < FAN_COUNT; i++)
    {
        if (g_Fan_Control_Handle.fans[i].enabled)
        {
            Fan_Unit_SetAngle(i, FAN_ANGLE_DEFAULT);
        }
    }
    
    g_Fan_Control_Handle.optimalAngle = FAN_ANGLE_DEFAULT;
}
