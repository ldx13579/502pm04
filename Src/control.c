#include "control.h"
#include "gpio_config.h"
#include "config.h"

ControlStatus_t g_ControlStatus;
static WindowPosition_t g_CurrentWindowPos = WINDOW_FULL_CLOSED;
extern uint32_t uwTick;

void Control_Init(void)
{
    g_ControlStatus.valveState = VALVE_STATE_CLOSED;
    g_ControlStatus.windowState = WINDOW_STATE_IDLE;
    g_ControlStatus.valveLastOpenTime = 0;
    g_ControlStatus.valveLastCloseTime = 0;
    g_ControlStatus.windowMoveStartTime = 0;
    g_ControlStatus.targetWindowPos = WINDOW_FULL_CLOSED;
    g_ControlStatus.emergencyStop = 0;
    g_ControlStatus.co2ReleaseStartTime = 0;
    g_ControlStatus.co2TotalOpenTime = 0;
    g_CurrentWindowPos = WINDOW_FULL_CLOSED;
    
    GPIO_ResetBits(RELAY_VALVE_PORT, RELAY_VALVE_PIN);
    GPIO_ResetBits(MOTOR_ROLLING_UP_PORT, MOTOR_ROLLING_UP_PIN);
    GPIO_ResetBits(MOTOR_ROLLING_DOWN_PORT, MOTOR_ROLLING_DOWN_PIN);
}

void Control_Valve_Open(void)
{
    if (g_ControlStatus.emergencyStop) return;
    
    if (g_ControlStatus.valveState == VALVE_STATE_CLOSED)
    {
        GPIO_SetBits(RELAY_VALVE_PORT, RELAY_VALVE_PIN);
        g_ControlStatus.valveState = VALVE_STATE_OPEN;
        g_ControlStatus.valveLastOpenTime = uwTick;
        g_ControlStatus.co2ReleaseStartTime = uwTick;
        g_SystemStatus.isValveOpen = 1;
    }
}

void Control_Valve_Close(void)
{
    if (g_ControlStatus.valveState == VALVE_STATE_OPEN)
    {
        if (g_ControlStatus.co2ReleaseStartTime > 0)
        {
            g_ControlStatus.co2TotalOpenTime += (uwTick - g_ControlStatus.co2ReleaseStartTime);
            g_ControlStatus.co2ReleaseStartTime = 0;
        }
        
        GPIO_ResetBits(RELAY_VALVE_PORT, RELAY_VALVE_PIN);
        g_ControlStatus.valveState = VALVE_STATE_CLOSED;
        g_ControlStatus.valveLastCloseTime = uwTick;
        g_SystemStatus.isValveOpen = 0;
    }
}

uint8_t Control_Valve_IsOpen(void)
{
    return (g_ControlStatus.valveState == VALVE_STATE_OPEN) ? 1 : 0;
}

static uint8_t Window_NeedMoveUp(WindowPosition_t current, WindowPosition_t target)
{
    return (target > current) ? 1 : 0;
}

static uint8_t Window_NeedMoveDown(WindowPosition_t current, WindowPosition_t target)
{
    return (target < current) ? 1 : 0;
}

void Control_Window_MoveTo(WindowPosition_t targetPos)
{
    if (g_ControlStatus.emergencyStop) return;
    if (targetPos > WINDOW_FULL_OPEN) targetPos = WINDOW_FULL_OPEN;
    
    if (g_ControlStatus.windowState != WINDOW_STATE_IDLE)
    {
        Control_Window_Stop();
    }
    
    if (targetPos == g_CurrentWindowPos)
    {
        return;
    }
    
    g_ControlStatus.targetWindowPos = targetPos;
    g_ControlStatus.windowMoveStartTime = uwTick;
    
    if (Window_NeedMoveUp(g_CurrentWindowPos, targetPos))
    {
        g_ControlStatus.windowState = WINDOW_STATE_MOVING_UP;
        GPIO_SetBits(MOTOR_ROLLING_UP_PORT, MOTOR_ROLLING_UP_PIN);
    }
    else if (Window_NeedMoveDown(g_CurrentWindowPos, targetPos))
    {
        g_ControlStatus.windowState = WINDOW_STATE_MOVING_DOWN;
        GPIO_SetBits(MOTOR_ROLLING_DOWN_PORT, MOTOR_ROLLING_DOWN_PIN);
    }
    
    g_SystemStatus.windowPos = targetPos;
}

void Control_Window_Stop(void)
{
    GPIO_ResetBits(MOTOR_ROLLING_UP_PORT, MOTOR_ROLLING_UP_PIN);
    GPIO_ResetBits(MOTOR_ROLLING_DOWN_PORT, MOTOR_ROLLING_DOWN_PIN);
    
    if (g_ControlStatus.windowState != WINDOW_STATE_IDLE)
    {
        uint32_t moveTime = uwTick - g_ControlStatus.windowMoveStartTime;
        uint8_t stepsMoved = (uint8_t)((moveTime * 4) / WINDOW_MOVE_TIME_MS);
        
        if (g_ControlStatus.windowState == WINDOW_STATE_MOVING_UP)
        {
            if (g_CurrentWindowPos + stepsMoved > WINDOW_FULL_OPEN)
                g_CurrentWindowPos = WINDOW_FULL_OPEN;
            else
                g_CurrentWindowPos += stepsMoved;
        }
        else
        {
            if (g_CurrentWindowPos < stepsMoved)
                g_CurrentWindowPos = WINDOW_FULL_CLOSED;
            else
                g_CurrentWindowPos -= stepsMoved;
        }
    }
    
    g_ControlStatus.windowState = WINDOW_STATE_IDLE;
    g_SystemStatus.windowPos = g_CurrentWindowPos;
}

WindowPosition_t Control_Window_GetCurrentPos(void)
{
    return g_CurrentWindowPos;
}

void Control_CO2_Update(uint16_t co2_current, uint16_t co2_target)
{
    uint32_t currentTime = uwTick;
    int16_t diff = (int16_t)co2_target - (int16_t)co2_current;
    
    if (g_SystemStatus.lightLux < 50.0f)
    {
        Control_Valve_Close();
        return;
    }
    
    if (g_SystemStatus.temperature > (float)(g_SystemConfig.tempThresholdHigh / 10.0f) ||
        g_SystemStatus.humidity > (float)g_SystemConfig.humidityThresholdHigh)
    {
        Control_Valve_Close();
        return;
    }
    
    switch (g_ControlStatus.valveState)
    {
        case VALVE_STATE_CLOSED:
            if (diff > 100)
            {
                if (currentTime - g_ControlStatus.valveLastCloseTime > VALVE_MIN_CLOSE_INTERVAL)
                {
                    Control_Valve_Open();
                }
            }
            break;
            
        case VALVE_STATE_OPEN:
            if (diff < 30)
            {
                if (currentTime - g_ControlStatus.valveLastOpenTime > VALVE_MIN_OPEN_INTERVAL)
                {
                    Control_Valve_Close();
                }
            }
            else if (co2_current > 1500)
            {
                Control_Valve_Close();
            }
            break;
            
        default:
            break;
    }
}

void Control_Window_Update(float temperature, float humidity)
{
    WindowPosition_t targetPos = WINDOW_FULL_CLOSED;
    float tempHigh = (float)g_SystemConfig.tempThresholdHigh / 10.0f;
    float tempLow = (float)g_SystemConfig.tempThresholdLow / 10.0f;
    float humHigh = (float)g_SystemConfig.humidityThresholdHigh;
    
    if (temperature > tempHigh + 3.0f)
    {
        targetPos = WINDOW_FULL_OPEN;
    }
    else if (temperature > tempHigh)
    {
        targetPos = WINDOW_50_OPEN;
    }
    else if (temperature > tempLow)
    {
        if (humidity > humHigh)
        {
            targetPos = WINDOW_25_OPEN;
        }
        else
        {
            targetPos = WINDOW_FULL_CLOSED;
        }
    }
    else
    {
        targetPos = WINDOW_FULL_CLOSED;
    }
    
    if (targetPos != g_CurrentWindowPos && g_ControlStatus.windowState == WINDOW_STATE_IDLE)
    {
        Control_Window_MoveTo(targetPos);
    }
}

void Control_Process(void)
{
    if (g_ControlStatus.windowState != WINDOW_STATE_IDLE)
    {
        uint32_t currentTime = uwTick;
        uint32_t moveTime = currentTime - g_ControlStatus.windowMoveStartTime;
        
        if (g_ControlStatus.windowState == WINDOW_STATE_MOVING_UP)
        {
            if (g_CurrentWindowPos < g_ControlStatus.targetWindowPos)
            {
                uint8_t neededSteps = g_ControlStatus.targetWindowPos - g_CurrentWindowPos;
                uint32_t neededTime = (uint32_t)neededSteps * WINDOW_MOVE_TIME_MS / 4;
                
                if (moveTime >= neededTime)
                {
                    g_CurrentWindowPos = g_ControlStatus.targetWindowPos;
                    Control_Window_Stop();
                }
            }
            else
            {
                Control_Window_Stop();
            }
        }
        else if (g_ControlStatus.windowState == WINDOW_STATE_MOVING_DOWN)
        {
            if (g_CurrentWindowPos > g_ControlStatus.targetWindowPos)
            {
                uint8_t neededSteps = g_CurrentWindowPos - g_ControlStatus.targetWindowPos;
                uint32_t neededTime = (uint32_t)neededSteps * WINDOW_MOVE_TIME_MS / 4;
                
                if (moveTime >= neededTime)
                {
                    g_CurrentWindowPos = g_ControlStatus.targetWindowPos;
                    Control_Window_Stop();
                }
            }
            else
            {
                Control_Window_Stop();
            }
        }
    }
}

uint32_t Control_Get_CO2_Release_Time(void)
{
    uint32_t totalTime = g_ControlStatus.co2TotalOpenTime;
    
    if (g_ControlStatus.valveState == VALVE_STATE_OPEN && g_ControlStatus.co2ReleaseStartTime > 0)
    {
        totalTime += (uwTick - g_ControlStatus.co2ReleaseStartTime);
    }
    
    return totalTime;
}

void Control_Reset_CO2_Release_Time(void)
{
    g_ControlStatus.co2TotalOpenTime = 0;
    if (g_ControlStatus.valveState == VALVE_STATE_OPEN)
    {
        g_ControlStatus.co2ReleaseStartTime = uwTick;
    }
}
