#ifndef __HMI_DISPLAY_H
#define __HMI_DISPLAY_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f10x.h"
#include "config.h"

#define HMI_BAUDRATE            115200
#define HMI_BUFFER_SIZE         128

#define HMI_CMD_START           0x55
#define HMI_CMD_END1            0x0D
#define HMI_CMD_END2            0x0A

typedef enum {
    PAGE_MAIN = 0,
    PAGE_SETTINGS,
    PAGE_HISTORY,
    PAGE_STATUS
} PageID_t;

typedef enum {
    COMPONENT_TEXT = 0,
    COMPONENT_NUMBER,
    COMPONENT_PROGRESS,
    COMPONENT_BUTTON,
    COMPONENT_SLIDER
} ComponentType_t;

void HMI_Init(void);
void HMI_SendString(char* str);
void HMI_SendCommand(char* cmd);
void HMI_SendEndSequence(void);

void HMI_SetPage(PageID_t page);
void HMI_SetText(char* component, char* text);
void HMI_SetNumber(char* component, int32_t value);
void HMI_SetFloat(char* component, float value, uint8_t decimals);
void HMI_SetProgress(char* component, uint8_t value);
void HMI_SetVisibility(char* component, uint8_t visible);
void HMI_SetColor(char* component, uint16_t color);

void HMI_Update_MainPage(void);
void HMI_Update_SettingsPage(void);
void HMI_Update_HistoryPage(uint8_t hour);
void HMI_Update_StatusPage(void);

void HMI_Process_Rx(void);
uint8_t HMI_GetRxData(uint8_t* data, uint8_t len);

#ifdef __cplusplus
}
#endif

#endif
