#ifndef __CONTROL_H
#define __CONTROL_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f10x.h"
#include "config.h"

#define WINDOW_MOVE_TIME_MS       5000
#define VALVE_MIN_OPEN_INTERVAL   30000
#define VALVE_MIN_CLOSE_INTERVAL  10000

typedef enum {
    VALVE_STATE_CLOSED = 0,
    VALVE_STATE_OPEN,
    VALVE_STATE_DELAY
} ValveState_t;

typedef enum {
    WINDOW_STATE_IDLE = 0,
    WINDOW_STATE_MOVING_UP,
    WINDOW_STATE_MOVING_DOWN
} WindowState_t;

typedef struct {
    ValveState_t valveState;
    WindowState_t windowState;
    uint32_t valveLastOpenTime;
    uint32_t valveLastCloseTime;
    uint32_t windowMoveStartTime;
    WindowPosition_t targetWindowPos;
    uint8_t emergencyStop;
    uint32_t co2ReleaseStartTime;
    uint32_t co2TotalOpenTime;
} ControlStatus_t;

extern ControlStatus_t g_ControlStatus;

void Control_Init(void);
void Control_Valve_Open(void);
void Control_Valve_Close(void);
uint8_t Control_Valve_IsOpen(void);

void Control_Window_MoveTo(WindowPosition_t targetPos);
void Control_Window_Stop(void);
WindowPosition_t Control_Window_GetCurrentPos(void);

void Control_CO2_Update(uint16_t co2_current, uint16_t co2_target);
void Control_Window_Update(float temperature, float humidity);
void Control_Process(void);

uint32_t Control_Get_CO2_Release_Time(void);
void Control_Reset_CO2_Release_Time(void);

#ifdef __cplusplus
}
#endif

#endif
