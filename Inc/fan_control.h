#ifndef __FAN_CONTROL_H
#define __FAN_CONTROL_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f10x.h"
#include "co2_distribution.h"
#include "config.h"

#define FAN_COUNT                  2
#define FAN_ANGLE_MIN              0
#define FAN_ANGLE_MAX              180
#define FAN_ANGLE_DEFAULT          90
#define FAN_ANGLE_STEP             15

#define FAN_SPEED_MIN              0
#define FAN_SPEED_MAX              100
#define FAN_SPEED_DEFAULT          50

#define FAN_CYCLE_INTERVAL_MS      30000
#define FAN_ADJUST_INTERVAL_MS     10000

#define PWM_FAN0_PORT              GPIOA
#define PWM_FAN0_PIN               GPIO_Pin_0
#define PWM_FAN0_TIM               TIM2
#define PWM_FAN0_TIM_CHANNEL       TIM_Channel_1

#define PWM_FAN1_PORT              GPIOA
#define PWM_FAN1_PIN               GPIO_Pin_1
#define PWM_FAN1_TIM               TIM2
#define PWM_FAN1_TIM_CHANNEL       TIM_Channel_2

#define FEEDBACK_FAN0_PORT         GPIOB
#define FEEDBACK_FAN0_PIN          GPIO_Pin_0
#define FEEDBACK_FAN1_PORT         GPIOB
#define FEEDBACK_FAN1_PIN          GPIO_Pin_1

#define FAN_MOVE_TIMEOUT_MS        5000
#define FAN_ANGLE_TOLERANCE        5

typedef enum {
    PWM_MODE_SERVO = 0,
    PWM_MODE_STEPPER
} PWM_Mode_t;

typedef enum {
    FEEDBACK_MODE_NONE = 0,
    FEEDBACK_MODE_POTENTIOMETER,
    FEEDBACK_MODE_ENCODER,
    FEEDBACK_MODE_LIMIT_SWITCH
} Feedback_Mode_t;

typedef struct {
    uint16_t currentDutyCycle;
    uint16_t targetDutyCycle;
    PWM_Mode_t pwmMode;
    Feedback_Mode_t feedbackMode;
    
    int16_t feedbackRawValue;
    int16_t feedbackAngle;
    uint8_t feedbackValid;
    
    uint8_t isMoving;
    uint32_t moveStartTime;
    int16_t moveTargetAngle;
    
    uint8_t closedLoopEnabled;
    uint8_t positionReached;
} Fan_PWM_State_t;

typedef enum {
    FAN_OK = 0,
    FAN_ERROR,
    FAN_TIMEOUT,
    FAN_NOT_INITIALIZED
} Fan_Status_t;

typedef enum {
    FAN_STATE_IDLE = 0,
    FAN_STATE_ROTATING,
    FAN_STATE_CYCLING,
    FAN_STATE_ERROR
} Fan_State_t;

typedef enum {
    FAN_DIR_CLOCKWISE = 0,
    FAN_DIR_COUNTERCLOCKWISE
} Fan_Direction_t;

typedef enum {
    FAN_LOCATION_LEFT = 0,
    FAN_LOCATION_RIGHT
} Fan_Location_t;

typedef struct {
    uint8_t id;
    Fan_Location_t location;
    Fan_State_t state;
    
    int16_t targetAngle;
    int16_t currentAngle;
    
    uint8_t targetSpeed;
    uint8_t currentSpeed;
    
    uint8_t enabled;
    uint8_t autoAdjust;
    uint8_t isRunning;
    
    uint32_t lastAdjustTime;
    uint32_t lastCycleTime;
    
    int16_t cycleStartAngle;
    int16_t cycleEndAngle;
    uint8_t cycleDirection;
    
    Fan_PWM_State_t pwmState;
} Fan_Unit_t;

typedef struct {
    uint8_t enabled;
    uint8_t autoMode;
    uint8_t cycleMode;
    
    Fan_Unit_t fans[FAN_COUNT];
    
    uint8_t optimalAngle;
    uint8_t circulationActive;
    uint32_t circulationStartTime;
    
    uint8_t needAdjustment;
    int16_t suggestedAngle;
    Sensor_Location_t deadZone;
    
    uint32_t lastUpdateTime;
} Fan_Control_Handle_t;

extern Fan_Control_Handle_t g_Fan_Control_Handle;

void Fan_Control_Init(void);
void Fan_Control_Enable(void);
void Fan_Control_Disable(void);
void Fan_Control_Configure(uint8_t autoMode, uint8_t cycleMode);

Fan_Status_t Fan_Unit_Enable(uint8_t fanId);
Fan_Status_t Fan_Unit_Disable(uint8_t fanId);
Fan_Status_t Fan_Unit_Start(uint8_t fanId, uint8_t speed);
Fan_Status_t Fan_Unit_Stop(uint8_t fanId);
Fan_Status_t Fan_Unit_SetSpeed(uint8_t fanId, uint8_t speed);
Fan_Status_t Fan_Unit_SetAngle(uint8_t fanId, int16_t angle);

int16_t Fan_Unit_GetCurrentAngle(uint8_t fanId);
uint8_t Fan_Unit_GetCurrentSpeed(uint8_t fanId);
Fan_State_t Fan_Unit_GetState(uint8_t fanId);

void Fan_Control_StartCirculation(void);
void Fan_Control_StopCirculation(void);
void Fan_Control_SetCirculationRange(int16_t startAngle, int16_t endAngle);

uint8_t Fan_Control_EvaluateDistribution(CO2_Distribution_Handle_t* distribution);
int16_t Fan_Control_CalculateOptimalAngle(Sensor_Location_t deadZone);
void Fan_Control_AdjustForDeadZone(Sensor_Location_t deadZone);

void Fan_Control_StartCycle(void);
void Fan_Control_ProcessCycle(void);
void Fan_Control_StepCycle(void);

void Fan_Control_SuggestAdjustment(Sensor_Location_t deadZone);
void Fan_Control_ExecuteAdjustment(void);
void Fan_Control_ConfirmAdjustment(void);

void Fan_Control_Process(void);
uint8_t Fan_Control_IsEnabled(void);
uint8_t Fan_Control_IsAutoMode(void);
uint8_t Fan_Control_IsCirculating(void);

uint8_t Fan_Control_NeedAdjustment(void);
int16_t Fan_Control_GetSuggestedAngle(void);
Sensor_Location_t Fan_Control_GetDetectedDeadZone(void);

void Fan_Control_ResetAll(void);
void Fan_Control_HomeAll(void);

void Fan_PWM_Init(void);
void Fan_PWM_DeInit(void);

uint16_t Fan_PWM_AngleToDutyCycle(int16_t angle);
int16_t Fan_PWM_DutyCycleToAngle(uint16_t dutyCycle);

Fan_Status_t Fan_PWM_SetDutyCycle(uint8_t fanId, uint16_t dutyCycle);
Fan_Status_t Fan_PWM_SetAngle(uint8_t fanId, int16_t angle);

Fan_Status_t Fan_PWM_StartMove(uint8_t fanId, int16_t targetAngle);
Fan_Status_t Fan_PWM_StopMove(uint8_t fanId);
uint8_t Fan_PWM_IsMoving(uint8_t fanId);
uint8_t Fan_PWM_PositionReached(uint8_t fanId);

int16_t Fan_Feedback_ReadAngle(uint8_t fanId);
uint16_t Fan_Feedback_ReadRaw(uint8_t fanId);
uint8_t Fan_Feedback_Valid(uint8_t fanId);

void Fan_ClosedLoop_Update(uint8_t fanId);
void Fan_ClosedLoop_Enable(uint8_t fanId);
void Fan_ClosedLoop_Disable(uint8_t fanId);

#ifdef __cplusplus
}
#endif

#endif
