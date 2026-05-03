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

static uint8_t g_pwmInitialized = 0;

void Fan_PWM_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_OCInitTypeDef TIM_OCInitStructure;
    
    if (g_pwmInitialized)
    {
        return;
    }
    
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_AFIO, ENABLE);
    
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    TIM_TimeBaseStructure.TIM_Period = PWM_TIM_PERIOD;
    TIM_TimeBaseStructure.TIM_Prescaler = PWM_TIM_PRESCALER;
    TIM_TimeBaseStructure.TIM_ClockDivision = 0;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure);
    
    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_Pulse = PWM_DUTY_CYCLE_MIN;
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;
    
    TIM_OC1Init(TIM2, &TIM_OCInitStructure);
    TIM_OC1PreloadConfig(TIM2, TIM_OCPreload_Enable);
    
    TIM_OC2Init(TIM2, &TIM_OCInitStructure);
    TIM_OC2PreloadConfig(TIM2, TIM_OCPreload_Enable);
    
    TIM_Cmd(TIM2, ENABLE);
    
    g_pwmInitialized = 1;
}

void Fan_PWM_DeInit(void)
{
    if (!g_pwmInitialized)
    {
        return;
    }
    
    TIM_Cmd(TIM2, DISABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, DISABLE);
    
    g_pwmInitialized = 0;
}

uint16_t Fan_PWM_AngleToDutyCycle(int16_t angle)
{
    float dutyCycle;
    
    if (angle < FAN_ANGLE_MIN)
    {
        angle = FAN_ANGLE_MIN;
    }
    if (angle > FAN_ANGLE_MAX)
    {
        angle = FAN_ANGLE_MAX;
    }
    
    dutyCycle = PWM_DUTY_CYCLE_MIN + 
                (float)(PWM_DUTY_CYCLE_MAX - PWM_DUTY_CYCLE_MIN) * 
                (float)angle / (float)FAN_ANGLE_MAX;
    
    return (uint16_t)(dutyCycle + 0.5f);
}

int16_t Fan_PWM_DutyCycleToAngle(uint16_t dutyCycle)
{
    float angle;
    
    if (dutyCycle < PWM_DUTY_CYCLE_MIN)
    {
        dutyCycle = PWM_DUTY_CYCLE_MIN;
    }
    if (dutyCycle > PWM_DUTY_CYCLE_MAX)
    {
        dutyCycle = PWM_DUTY_CYCLE_MAX;
    }
    
    angle = (float)(dutyCycle - PWM_DUTY_CYCLE_MIN) * 
            (float)FAN_ANGLE_MAX / 
            (float)(PWM_DUTY_CYCLE_MAX - PWM_DUTY_CYCLE_MIN);
    
    return (int16_t)(angle + 0.5f);
}

Fan_Status_t Fan_PWM_SetDutyCycle(uint8_t fanId, uint16_t dutyCycle)
{
    if (fanId >= FAN_COUNT)
    {
        return FAN_ERROR;
    }
    
    if (!g_pwmInitialized)
    {
        Fan_PWM_Init();
    }
    
    if (dutyCycle < PWM_DUTY_CYCLE_MIN)
    {
        dutyCycle = PWM_DUTY_CYCLE_MIN;
    }
    if (dutyCycle > PWM_DUTY_CYCLE_MAX)
    {
        dutyCycle = PWM_DUTY_CYCLE_MAX;
    }
    
    g_Fan_Control_Handle.fans[fanId].pwmState.targetDutyCycle = dutyCycle;
    g_Fan_Control_Handle.fans[fanId].pwmState.currentDutyCycle = dutyCycle;
    
    if (fanId == 0)
    {
        TIM_SetCompare1(TIM2, dutyCycle);
    }
    else if (fanId == 1)
    {
        TIM_SetCompare2(TIM2, dutyCycle);
    }
    
    return FAN_OK;
}

Fan_Status_t Fan_PWM_SetAngle(uint8_t fanId, int16_t angle)
{
    uint16_t dutyCycle;
    
    if (fanId >= FAN_COUNT)
    {
        return FAN_ERROR;
    }
    
    dutyCycle = Fan_PWM_AngleToDutyCycle(angle);
    
    return Fan_PWM_SetDutyCycle(fanId, dutyCycle);
}

Fan_Status_t Fan_PWM_StartMove(uint8_t fanId, int16_t targetAngle)
{
    if (fanId >= FAN_COUNT)
    {
        return FAN_ERROR;
    }
    
    if (!g_Fan_Control_Handle.fans[fanId].enabled)
    {
        return FAN_ERROR;
    }
    
    if (targetAngle < FAN_ANGLE_MIN)
    {
        targetAngle = FAN_ANGLE_MIN;
    }
    if (targetAngle > FAN_ANGLE_MAX)
    {
        targetAngle = FAN_ANGLE_MAX;
    }
    
    g_Fan_Control_Handle.fans[fanId].pwmState.moveTargetAngle = targetAngle;
    g_Fan_Control_Handle.fans[fanId].pwmState.isMoving = 1;
    g_Fan_Control_Handle.fans[fanId].pwmState.positionReached = 0;
    g_Fan_Control_Handle.fans[fanId].pwmState.moveStartTime = uwTick;
    
    Fan_PWM_SetAngle(fanId, targetAngle);
    
    g_Fan_Control_Handle.fans[fanId].targetAngle = targetAngle;
    g_Fan_Control_Handle.fans[fanId].state = FAN_STATE_ROTATING;
    
    return FAN_OK;
}

Fan_Status_t Fan_PWM_StopMove(uint8_t fanId)
{
    if (fanId >= FAN_COUNT)
    {
        return FAN_ERROR;
    }
    
    g_Fan_Control_Handle.fans[fanId].pwmState.isMoving = 0;
    g_Fan_Control_Handle.fans[fanId].state = FAN_STATE_IDLE;
    
    return FAN_OK;
}

uint8_t Fan_PWM_IsMoving(uint8_t fanId)
{
    if (fanId >= FAN_COUNT)
    {
        return 0;
    }
    
    return g_Fan_Control_Handle.fans[fanId].pwmState.isMoving;
}

uint8_t Fan_PWM_PositionReached(uint8_t fanId)
{
    int16_t angleDiff;
    int16_t feedbackAngle;
    
    if (fanId >= FAN_COUNT)
    {
        return 1;
    }
    
    if (!g_Fan_Control_Handle.fans[fanId].pwmState.isMoving)
    {
        return 1;
    }
    
    if (uwTick - g_Fan_Control_Handle.fans[fanId].pwmState.moveStartTime > FAN_MOVE_TIMEOUT_MS)
    {
        g_Fan_Control_Handle.fans[fanId].pwmState.isMoving = 0;
        g_Fan_Control_Handle.fans[fanId].state = FAN_STATE_ERROR;
        return 1;
    }
    
    if (g_Fan_Control_Handle.fans[fanId].pwmState.closedLoopEnabled &&
        g_Fan_Control_Handle.fans[fanId].pwmState.feedbackMode != FEEDBACK_MODE_NONE)
    {
        feedbackAngle = Fan_Feedback_ReadAngle(fanId);
        angleDiff = abs(feedbackAngle - g_Fan_Control_Handle.fans[fanId].pwmState.moveTargetAngle);
        
        if (angleDiff <= FAN_ANGLE_TOLERANCE)
        {
            g_Fan_Control_Handle.fans[fanId].pwmState.positionReached = 1;
            g_Fan_Control_Handle.fans[fanId].pwmState.isMoving = 0;
            g_Fan_Control_Handle.fans[fanId].currentAngle = feedbackAngle;
            g_Fan_Control_Handle.fans[fanId].state = FAN_STATE_IDLE;
            return 1;
        }
    }
    else
    {
        g_Fan_Control_Handle.fans[fanId].currentAngle = 
            g_Fan_Control_Handle.fans[fanId].pwmState.moveTargetAngle;
        g_Fan_Control_Handle.fans[fanId].pwmState.positionReached = 1;
        g_Fan_Control_Handle.fans[fanId].pwmState.isMoving = 0;
        g_Fan_Control_Handle.fans[fanId].state = FAN_STATE_IDLE;
        return 1;
    }
    
    return g_Fan_Control_Handle.fans[fanId].pwmState.positionReached;
}

int16_t Fan_Feedback_ReadAngle(uint8_t fanId)
{
    if (fanId >= FAN_COUNT)
    {
        return 0;
    }
    
    return g_Fan_Control_Handle.fans[fanId].pwmState.feedbackAngle;
}

uint16_t Fan_Feedback_ReadRaw(uint8_t fanId)
{
    if (fanId >= FAN_COUNT)
    {
        return 0;
    }
    
    return (uint16_t)g_Fan_Control_Handle.fans[fanId].pwmState.feedbackRawValue;
}

uint8_t Fan_Feedback_Valid(uint8_t fanId)
{
    if (fanId >= FAN_COUNT)
    {
        return 0;
    }
    
    return g_Fan_Control_Handle.fans[fanId].pwmState.feedbackValid;
}

void Fan_ClosedLoop_Update(uint8_t fanId)
{
    int16_t currentAngle;
    int16_t targetAngle;
    int16_t angleDiff;
    uint16_t newDutyCycle;
    
    if (fanId >= FAN_COUNT)
    {
        return;
    }
    
    if (!g_Fan_Control_Handle.fans[fanId].pwmState.closedLoopEnabled)
    {
        return;
    }
    
    if (g_Fan_Control_Handle.fans[fanId].pwmState.feedbackMode == FEEDBACK_MODE_NONE)
    {
        return;
    }
    
    currentAngle = Fan_Feedback_ReadAngle(fanId);
    targetAngle = g_Fan_Control_Handle.fans[fanId].targetAngle;
    angleDiff = targetAngle - currentAngle;
    
    if (abs(angleDiff) > FAN_ANGLE_TOLERANCE)
    {
        if (angleDiff > 0)
        {
            newDutyCycle = g_Fan_Control_Handle.fans[fanId].pwmState.currentDutyCycle + 10;
        }
        else
        {
            newDutyCycle = g_Fan_Control_Handle.fans[fanId].pwmState.currentDutyCycle - 10;
        }
        
        Fan_PWM_SetDutyCycle(fanId, newDutyCycle);
    }
    else
    {
        g_Fan_Control_Handle.fans[fanId].pwmState.positionReached = 1;
        g_Fan_Control_Handle.fans[fanId].pwmState.isMoving = 0;
    }
}

void Fan_ClosedLoop_Enable(uint8_t fanId)
{
    if (fanId >= FAN_COUNT)
    {
        return;
    }
    
    g_Fan_Control_Handle.fans[fanId].pwmState.closedLoopEnabled = 1;
}

void Fan_ClosedLoop_Disable(uint8_t fanId)
{
    if (fanId >= FAN_COUNT)
    {
        return;
    }
    
    g_Fan_Control_Handle.fans[fanId].pwmState.closedLoopEnabled = 0;
}
