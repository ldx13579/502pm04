#ifndef __CONTROL_H
#define __CONTROL_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f10x.h"
#include "config.h"

#define WINDOW_MOVE_TIME_MS           5000
#define WINDOW_MAX_MOVE_TIME_MS       15000
#define WINDOW_STALL_CHECK_INTERVAL   500
#define WINDOW_STALL_TIMEOUT_COUNT    5

#define VALVE_MIN_OPEN_INTERVAL       30000
#define VALVE_MIN_CLOSE_INTERVAL      10000
#define VALVE_CALIBRATION_INTERVAL    30000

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
    
    uint8_t windowStallCount;
    uint32_t windowLastStallCheckTime;
    WindowPosition_t windowLastPosCheck;
    uint8_t windowInFault;
    WindowFault_t windowFaultType;
    
    uint32_t valveValidStartTime;
    uint32_t valveValidTotalTime;
    uint8_t isValveOpenValid;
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

void Control_Window_ClearFault(void);
uint8_t Control_Window_HasFault(void);
WindowFault_t Control_Window_GetFaultType(void);

uint32_t Control_Get_Valid_Release_Time(void);
void Control_Reset_Valid_Release_Time(void);
uint8_t Control_Is_Night_Mode(void);
void Control_Update_Night_Mode(float lightLux);
void Control_Update_Night_Mode_With_Time(float lightLux, uint8_t currentHour);

void Control_Window_ClearFault_And_Reset(void);
void Control_Window_Start_Reset(void);
uint8_t Control_Window_Is_Resetting(void);

#ifdef __cplusplus
}
#endif

#endif
