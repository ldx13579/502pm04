#include "hmi_display.h"
#include "gpio_config.h"
#include "control.h"
#include "photosynthesis.h"
#include <stdio.h>
#include <string.h>

static uint8_t hmi_rx_buffer[HMI_BUFFER_SIZE];
static uint8_t hmi_rx_index = 0;
extern uint32_t uwTick;

void HMI_Init(void)
{
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;
    
    RCC_APB2PeriphClockCmd(USART_HMI_CLK, ENABLE);
    
    USART_InitStructure.USART_BaudRate = HMI_BAUDRATE;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    
    USART_Init(USART_HMI, &USART_InitStructure);
    USART_Cmd(USART_HMI, ENABLE);
    
    NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
    
    USART_ITConfig(USART_HMI, USART_IT_RXNE, ENABLE);
    
    hmi_rx_index = 0;
    memset(hmi_rx_buffer, 0, HMI_BUFFER_SIZE);
}

void HMI_SendString(char* str)
{
    while (*str != '\0')
    {
        while (USART_GetFlagStatus(USART_HMI, USART_FLAG_TXE) == RESET);
        USART_SendData(USART_HMI, *str++);
    }
}

void HMI_SendEndSequence(void)
{
    while (USART_GetFlagStatus(USART_HMI, USART_FLAG_TXE) == RESET);
    USART_SendData(USART_HMI, HMI_CMD_END1);
    while (USART_GetFlagStatus(USART_HMI, USART_FLAG_TXE) == RESET);
    USART_SendData(USART_HMI, HMI_CMD_END2);
}

void HMI_SendCommand(char* cmd)
{
    HMI_SendString(cmd);
    HMI_SendEndSequence();
}

void HMI_SetPage(PageID_t page)
{
    char buffer[32];
    sprintf(buffer, "page %d", page);
    HMI_SendCommand(buffer);
}

void HMI_SetText(char* component, char* text)
{
    char buffer[64];
    sprintf(buffer, "%s.txt=\"%s\"", component, text);
    HMI_SendCommand(buffer);
}

void HMI_SetNumber(char* component, int32_t value)
{
    char buffer[64];
    sprintf(buffer, "%s.val=%ld", component, value);
    HMI_SendCommand(buffer);
}

void HMI_SetFloat(char* component, float value, uint8_t decimals)
{
    char buffer[64];
    int32_t int_part;
    int32_t frac_part;
    float multiplier;
    uint8_t i;
    
    multiplier = 1.0f;
    for (i = 0; i < decimals; i++)
    {
        multiplier *= 10.0f;
    }
    
    if (value >= 0)
    {
        int_part = (int32_t)value;
        frac_part = (int32_t)((value - int_part) * multiplier + 0.5f);
    }
    else
    {
        int_part = (int32_t)value;
        frac_part = (int32_t)((int_part - value) * multiplier + 0.5f);
    }
    
    if (decimals == 0)
    {
        sprintf(buffer, "%s.val=%ld", component, int_part);
    }
    else if (decimals == 1)
    {
        sprintf(buffer, "%s.txt=\"%ld.%01ld\"", component, int_part, frac_part);
    }
    else if (decimals == 2)
    {
        sprintf(buffer, "%s.txt=\"%ld.%02ld\"", component, int_part, frac_part);
    }
    else
    {
        sprintf(buffer, "%s.val=%ld", component, (int32_t)(value * multiplier));
    }
    
    HMI_SendCommand(buffer);
}

void HMI_SetProgress(char* component, uint8_t value)
{
    char buffer[32];
    if (value > 100) value = 100;
    sprintf(buffer, "%s.val=%d", component, value);
    HMI_SendCommand(buffer);
}

void HMI_SetVisibility(char* component, uint8_t visible)
{
    char buffer[32];
    sprintf(buffer, "vis %s,%d", component, visible ? 1 : 0);
    HMI_SendCommand(buffer);
}

void HMI_SetColor(char* component, uint16_t color)
{
    char buffer[32];
    sprintf(buffer, "%s.bco=%d", component, color);
    HMI_SendCommand(buffer);
}

void HMI_Update_MainPage(void)
{
    char buffer[32];
    
    HMI_SetNumber("co2_current", g_SystemStatus.co2Concentration);
    HMI_SetNumber("co2_target", g_SystemStatus.co2Target);
    
    HMI_SetFloat("temp_val", g_SystemStatus.temperature, 1);
    HMI_SetFloat("hum_val", g_SystemStatus.humidity, 1);
    HMI_SetFloat("light_val", g_SystemStatus.lightLux, 0);
    
    HMI_SetFloat("efficiency", g_SystemStatus.efficiency, 1);
    HMI_SetNumber("daily_release", (int32_t)g_SystemStatus.dailyReleaseAmount);
    
    if (g_SystemStatus.isValveOpen)
    {
        HMI_SetText("valve_status", "开启");
        HMI_SetColor("valve_status", 63488);
    }
    else
    {
        HMI_SetText("valve_status", "关闭");
        HMI_SetColor("valve_status", 2016);
    }
    
    switch (g_SystemStatus.windowPos)
    {
        case WINDOW_FULL_CLOSED:
            HMI_SetText("window_status", "全关");
            break;
        case WINDOW_25_OPEN:
            HMI_SetText("window_status", "25%");
            break;
        case WINDOW_50_OPEN:
            HMI_SetText("window_status", "50%");
            break;
        case WINDOW_75_OPEN:
            HMI_SetText("window_status", "75%");
            break;
        case WINDOW_FULL_OPEN:
            HMI_SetText("window_status", "全开");
            break;
        default:
            HMI_SetText("window_status", "未知");
            break;
    }
    
    switch (g_SystemConfig.cropType)
    {
        case CROP_TOMATO:
            HMI_SetText("crop_type", "番茄");
            break;
        case CROP_CUCUMBER:
            HMI_SetText("crop_type", "黄瓜");
            break;
        case CROP_PEPPER:
            HMI_SetText("crop_type", "辣椒");
            break;
        case CROP_LETTUCE:
            HMI_SetText("crop_type", "生菜");
            break;
        default:
            HMI_SetText("crop_type", "未知");
            break;
    }
    
    HMI_SetFloat("lai_val", g_SystemConfig.lai, 1);
}

void HMI_Update_SettingsPage(void)
{
    HMI_SetNumber("temp_high", g_SystemConfig.tempThresholdHigh / 10);
    HMI_SetNumber("temp_low", g_SystemConfig.tempThresholdLow / 10);
    HMI_SetNumber("hum_high", g_SystemConfig.humidityThresholdHigh);
    HMI_SetNumber("co2_base", g_SystemConfig.co2BaseTarget);
}

void HMI_Update_HistoryPage(uint8_t hour)
{
    char buffer[16];
    
    if (hour < MAX_HOUR_LOGS)
    {
        sprintf(buffer, "小时:%02d", hour);
        HMI_SetText("hour_label", buffer);
    }
}

void HMI_Update_StatusPage(void)
{
    HMI_SetNumber("total_release", (int32_t)g_SystemStatus.totalReleaseAmount);
    
    if (g_SystemStatus.systemMode)
    {
        HMI_SetText("system_mode", "自动");
    }
    else
    {
        HMI_SetText("system_mode", "手动");
    }
}

void HMI_Process_Rx(void)
{
    if (hmi_rx_index >= 4)
    {
        if (hmi_rx_buffer[hmi_rx_index - 2] == HMI_CMD_END1 && 
            hmi_rx_buffer[hmi_rx_index - 1] == HMI_CMD_END2)
        {
            hmi_rx_buffer[hmi_rx_index] = '\0';
            hmi_rx_index = 0;
        }
    }
}

uint8_t HMI_GetRxData(uint8_t* data, uint8_t len)
{
    if (len > hmi_rx_index)
    {
        len = hmi_rx_index;
    }
    
    if (len > 0 && data != NULL)
    {
        memcpy(data, hmi_rx_buffer, len);
        return len;
    }
    
    return 0;
}

void USART1_IRQHandler(void)
{
    if (USART_GetITStatus(USART_HMI, USART_IT_RXNE) != RESET)
    {
        uint8_t ch = USART_ReceiveData(USART_HMI);
        
        if (hmi_rx_index < HMI_BUFFER_SIZE - 1)
        {
            hmi_rx_buffer[hmi_rx_index++] = ch;
        }
        else
        {
            hmi_rx_index = 0;
        }
    }
}
