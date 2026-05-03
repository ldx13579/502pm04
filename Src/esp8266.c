#include "esp8266.h"
#include "gpio_config.h"
#include <string.h>
#include <stdio.h>

ESP8266_Handle_t g_ESP8266_Handle;
extern uint32_t uwTick;

static void ESP8266_SendString(const char* str)
{
    while (*str)
    {
        while (USART_GetFlagStatus(ESP8266_USART, USART_FLAG_TXE) == RESET);
        USART_SendData(ESP8266_USART, *str++);
    }
}

static uint8_t ESP8266_WaitForResponse(const char* expectedResponse, 
                                         char* responseBuffer,
                                         uint16_t maxResponseLen,
                                         uint32_t timeout)
{
    uint32_t startTime = uwTick;
    uint16_t responseLen = 0;
    char* found = NULL;
    
    if (responseBuffer != NULL && maxResponseLen > 0)
    {
        memset(responseBuffer, 0, maxResponseLen);
    }
    
    while ((uwTick - startTime) < timeout)
    {
        if (USART_GetFlagStatus(ESP8266_USART, USART_FLAG_RXNE) == SET)
        {
            char c = (char)USART_ReceiveData(ESP8266_USART);
            
            if (responseBuffer != NULL && responseLen < maxResponseLen - 1)
            {
                responseBuffer[responseLen++] = c;
                responseBuffer[responseLen] = '\0';
            }
            
            if (expectedResponse != NULL)
            {
                if (responseBuffer != NULL && responseLen >= strlen(expectedResponse))
                {
                    found = strstr(responseBuffer, expectedResponse);
                    if (found != NULL)
                    {
                        return 1;
                    }
                }
            }
        }
    }
    
    if (expectedResponse == NULL)
    {
        return 1;
    }
    
    return 0;
}

void ESP8266_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    RCC_APB2PeriphClockCmd(ESP8266_TX_CLK | ESP8266_RX_CLK | 
                            ESP8266_RST_CLK | ESP8266_CHPD_CLK, ENABLE);
    
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);
    
    GPIO_PinRemapConfig(GPIO_PartialRemap_USART3, ENABLE);
    
    GPIO_InitStructure.GPIO_Pin = ESP8266_TX_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(ESP8266_TX_PORT, &GPIO_InitStructure);
    
    GPIO_InitStructure.GPIO_Pin = ESP8266_RX_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(ESP8266_RX_PORT, &GPIO_InitStructure);
    
    GPIO_InitStructure.GPIO_Pin = ESP8266_RST_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(ESP8266_RST_PORT, &GPIO_InitStructure);
    
    GPIO_InitStructure.GPIO_Pin = ESP8266_CHPD_PIN;
    GPIO_Init(ESP8266_CHPD_PORT, &GPIO_InitStructure);
    
    GPIO_SetBits(ESP8266_RST_PORT, ESP8266_RST_PIN);
    GPIO_SetBits(ESP8266_CHPD_PORT, ESP8266_CHPD_PIN);
}

void ESP8266_USART_Init(void)
{
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;
    
    RCC_APB1PeriphClockCmd(ESP8266_USART_CLK, ENABLE);
    
    USART_InitStructure.USART_BaudRate = ESP8266_USART_BAUDRATE;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(ESP8266_USART, &USART_InitStructure);
    
    NVIC_InitStructure.NVIC_IRQChannel = ESP8266_USART_IRQ;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
    
    USART_ITConfig(ESP8266_USART, USART_IT_RXNE, ENABLE);
    
    USART_Cmd(ESP8266_USART, ENABLE);
}

void ESP8266_USART_IRQHandler(void)
{
    if (USART_GetITStatus(ESP8266_USART, USART_IT_RXNE) != RESET)
    {
        char c = (char)USART_ReceiveData(ESP8266_USART);
        
        if (g_ESP8266_Handle.rxDataLen < ESP8266_BUFFER_SIZE - 1)
        {
            g_ESP8266_Handle.rxBuffer[g_ESP8266_Handle.rxDataLen++] = c;
            g_ESP8266_Handle.rxBuffer[g_ESP8266_Handle.rxDataLen] = '\0';
        }
    }
}

ESP8266_Status_t ESP8266_SendCommand(const char* cmd, const char* expectedResponse,
                                        char* responseBuffer, uint16_t maxResponseLen,
                                        uint32_t timeout)
{
    if (cmd == NULL)
    {
        return ESP8266_ERROR;
    }
    
    ESP8266_ClearRxBuffer();
    
    ESP8266_SendString(cmd);
    ESP8266_SendString("\r\n");
    
    if (ESP8266_WaitForResponse(expectedResponse, responseBuffer, 
                                  maxResponseLen, timeout))
    {
        return ESP8266_OK;
    }
    
    return ESP8266_TIMEOUT;
}

ESP8266_Status_t ESP8266_Reset(void)
{
    char response[128];
    ESP8266_Status_t status;
    
    GPIO_ResetBits(ESP8266_RST_PORT, ESP8266_RST_PIN);
    Delay_ms(100);
    GPIO_SetBits(ESP8266_RST_PORT, ESP8266_RST_PIN);
    Delay_ms(500);
    
    status = ESP8266_SendCommand("AT", "OK", response, sizeof(response), 2000);
    
    if (status != ESP8266_OK)
    {
        return ESP8266_TIMEOUT;
    }
    
    g_ESP8266_Handle.state = ESP8266_STATE_RESET;
    
    return ESP8266_OK;
}

ESP8266_Status_t ESP8266_SetMode(ESP8266_WiFiMode_t mode)
{
    char cmd[64];
    char response[128];
    
    if (mode < ESP8266_STA_MODE || mode > ESP8266_STA_AP_MODE)
    {
        return ESP8266_ERROR;
    }
    
    sprintf(cmd, "AT+CWMODE_CUR=%d", mode);
    
    return ESP8266_SendCommand(cmd, "OK", response, sizeof(response), 2000);
}

ESP8266_Status_t ESP8266_ConnectWiFi(const char* ssid, const char* password)
{
    char cmd[256];
    char response[256];
    ESP8266_Status_t status;
    
    if (ssid == NULL || password == NULL)
    {
        return ESP8266_ERROR;
    }
    
    strncpy(g_ESP8266_Handle.wifiInfo.ssid, ssid, ESP8266_WIFI_SSID_MAX_LEN);
    strncpy(g_ESP8266_Handle.wifiInfo.password, password, ESP8266_WIFI_PASS_MAX_LEN);
    
    sprintf(cmd, "AT+CWJAP_CUR=\"%s\",\"%s\"", ssid, password);
    
    status = ESP8266_SendCommand(cmd, "OK", response, sizeof(response), 
                                   ESP8266_CONNECT_TIMEOUT);
    
    if (status == ESP8266_OK)
    {
        g_ESP8266_Handle.wifiInfo.isConnected = 1;
        g_ESP8266_Handle.state = ESP8266_STATE_WIFI_CONNECTED;
    }
    else
    {
        g_ESP8266_Handle.wifiInfo.isConnected = 0;
    }
    
    return status;
}

ESP8266_Status_t ESP8266_DisconnectWiFi(void)
{
    char response[128];
    ESP8266_Status_t status;
    
    status = ESP8266_SendCommand("AT+CWQAP", "OK", response, sizeof(response), 2000);
    
    if (status == ESP8266_OK)
    {
        g_ESP8266_Handle.wifiInfo.isConnected = 0;
    }
    
    return status;
}

ESP8266_Status_t ESP8266_CheckWiFiStatus(uint8_t* isConnected)
{
    char response[256];
    ESP8266_Status_t status;
    
    if (isConnected == NULL)
    {
        return ESP8266_ERROR;
    }
    
    status = ESP8266_SendCommand("AT+CIPSTATUS", "OK", response, sizeof(response), 2000);
    
    if (status == ESP8266_OK)
    {
        if (strstr(response, "CWJAP") != NULL)
        {
            *isConnected = 1;
            g_ESP8266_Handle.wifiInfo.isConnected = 1;
        }
        else
        {
            *isConnected = 0;
            g_ESP8266_Handle.wifiInfo.isConnected = 0;
        }
    }
    
    return status;
}

ESP8266_Status_t ESP8266_StartConnection(uint8_t linkId, ESP8266_ConnType_t type, 
                                             const char* host, uint16_t port)
{
    char cmd[256];
    char response[256];
    const char* typeStr = (type == ESP8266_CONN_TYPE_TCP) ? "TCP" : "UDP";
    ESP8266_Status_t status;
    
    if (host == NULL)
    {
        return ESP8266_ERROR;
    }
    
    strncpy(g_ESP8266_Handle.serverInfo.host, host, ESP8266_API_HOST_MAX_LEN);
    g_ESP8266_Handle.serverInfo.port = port;
    g_ESP8266_Handle.serverInfo.connType = type;
    g_ESP8266_Handle.serverInfo.linkId = linkId;
    
    sprintf(cmd, "AT+CIPSTART=%d,\"%s\",\"%s\",%d", linkId, typeStr, host, port);
    
    status = ESP8266_SendCommand(cmd, "CONNECT", response, sizeof(response), 10000);
    
    if (status == ESP8266_OK)
    {
        g_ESP8266_Handle.serverInfo.isConnected = 1;
        g_ESP8266_Handle.state = ESP8266_STATE_SERVER_CONNECTED;
    }
    
    return status;
}

ESP8266_Status_t ESP8266_CloseConnection(uint8_t linkId)
{
    char cmd[64];
    char response[128];
    ESP8266_Status_t status;
    
    sprintf(cmd, "AT+CIPCLOSE=%d", linkId);
    
    status = ESP8266_SendCommand(cmd, "CLOSED", response, sizeof(response), 2000);
    
    if (status == ESP8266_OK)
    {
        g_ESP8266_Handle.serverInfo.isConnected = 0;
    }
    
    return status;
}

ESP8266_Status_t ESP8266_SendData(uint8_t linkId, const char* data, uint16_t len)
{
    char cmd[64];
    char response[128];
    ESP8266_Status_t status;
    uint16_t i;
    
    if (data == NULL || len == 0)
    {
        return ESP8266_ERROR;
    }
    
    sprintf(cmd, "AT+CIPSEND=%d,%d", linkId, len);
    
    status = ESP8266_SendCommand(cmd, ">", response, sizeof(response), 2000);
    
    if (status != ESP8266_OK)
    {
        return status;
    }
    
    for (i = 0; i < len; i++)
    {
        while (USART_GetFlagStatus(ESP8266_USART, USART_FLAG_TXE) == RESET);
        USART_SendData(ESP8266_USART, data[i]);
    }
    
    status = ESP8266_SendCommand("", "SEND OK", response, sizeof(response), 5000);
    
    return status;
}

ESP8266_Status_t ESP8266_ReceiveData(uint8_t linkId, char* buffer, 
                                        uint16_t maxLen, uint16_t* actualLen, 
                                        uint32_t timeout)
{
    uint32_t startTime = uwTick;
    uint16_t len = 0;
    char* ipdStart = NULL;
    char* colonPtr = NULL;
    uint16_t dataLen = 0;
    
    if (buffer == NULL || actualLen == NULL)
    {
        return ESP8266_ERROR;
    }
    
    memset(buffer, 0, maxLen);
    *actualLen = 0;
    
    while ((uwTick - startTime) < timeout)
    {
        if (g_ESP8266_Handle.rxDataLen > 0)
        {
            if (strstr(g_ESP8266_Handle.rxBuffer, "+IPD,") != NULL)
            {
                ipdStart = strstr(g_ESP8266_Handle.rxBuffer, "+IPD,");
                if (ipdStart != NULL)
                {
                    colonPtr = strchr(ipdStart, ':');
                    if (colonPtr != NULL)
                    {
                        sscanf(ipdStart, "+IPD,%*d,%hu:", &dataLen);
                        
                        colonPtr++;
                        
                        while (len < dataLen && len < maxLen - 1 && *colonPtr != '\0')
                        {
                            buffer[len++] = *colonPtr++;
                        }
                        buffer[len] = '\0';
                        *actualLen = len;
                        
                        ESP8266_ClearRxBuffer();
                        
                        return ESP8266_OK;
                    }
                }
            }
        }
        
        Delay_ms(10);
    }
    
    return ESP8266_TIMEOUT;
}

ESP8266_Status_t ESP8266_HTTP_GET(const char* host, uint16_t port, const char* path,
                                     char* response, uint16_t maxResponseLen,
                                     uint16_t* responseLen, uint32_t timeout)
{
    char httpRequest[512];
    uint16_t requestLen;
    ESP8266_Status_t status;
    uint32_t startTime = uwTick;
    uint16_t totalLen = 0;
    char tempBuffer[256];
    uint16_t tempLen;
    
    if (host == NULL || path == NULL || response == NULL || responseLen == NULL)
    {
        return ESP8266_ERROR;
    }
    
    *responseLen = 0;
    memset(response, 0, maxResponseLen);
    
    if (!g_ESP8266_Handle.wifiInfo.isConnected)
    {
        return ESP8266_ERROR;
    }
    
    status = ESP8266_StartConnection(0, ESP8266_CONN_TYPE_TCP, host, port);
    
    if (status != ESP8266_OK)
    {
        return status;
    }
    
    sprintf(httpRequest, 
            "GET %s HTTP/1.1\r\n"
            "Host: %s\r\n"
            "Connection: close\r\n"
            "\r\n",
            path, host);
    
    requestLen = (uint16_t)strlen(httpRequest);
    
    status = ESP8266_SendData(0, httpRequest, requestLen);
    
    if (status != ESP8266_OK)
    {
        ESP8266_CloseConnection(0);
        return status;
    }
    
    while ((uwTick - startTime) < timeout && totalLen < maxResponseLen - 1)
    {
        status = ESP8266_ReceiveData(0, tempBuffer, sizeof(tempBuffer) - 1, &tempLen, 1000);
        
        if (status == ESP8266_OK && tempLen > 0)
        {
            if (totalLen + tempLen < maxResponseLen - 1)
            {
                memcpy(response + totalLen, tempBuffer, tempLen);
                totalLen += tempLen;
                response[totalLen] = '\0';
            }
            else
            {
                break;
            }
        }
        
        if (strstr(response, "HTTP/1.1") != NULL && 
            (strstr(response, "\r\n\r\n") != NULL || 
             strstr(response, "\n\n") != NULL))
        {
            break;
        }
    }
    
    *responseLen = totalLen;
    
    ESP8266_CloseConnection(0);
    
    return (totalLen > 0) ? ESP8266_OK : ESP8266_TIMEOUT;
}

ESP8266_Status_t ESP8266_Init(void)
{
    ESP8266_Status_t status;
    
    memset(&g_ESP8266_Handle, 0, sizeof(g_ESP8266_Handle));
    g_ESP8266_Handle.state = ESP8266_STATE_INIT;
    g_ESP8266_Handle.enabled = 0;
    
    ESP8266_GPIO_Init();
    ESP8266_USART_Init();
    
    Delay_ms(1000);
    
    status = ESP8266_Reset();
    
    if (status == ESP8266_OK)
    {
        status = ESP8266_SetMode(ESP8266_STA_MODE);
    }
    
    if (status == ESP8266_OK)
    {
        g_ESP8266_Handle.state = ESP8266_STATE_IDLE;
        g_ESP8266_Handle.enabled = 1;
    }
    
    return status;
}

void ESP8266_Process(void)
{
    if (!g_ESP8266_Handle.enabled)
    {
        return;
    }
}

void ESP8266_ClearRxBuffer(void)
{
    g_ESP8266_Handle.rxDataLen = 0;
    g_ESP8266_Handle.rxBuffer[0] = '\0';
}

uint8_t ESP8266_IsAvailable(void)
{
    return g_ESP8266_Handle.enabled && g_ESP8266_Handle.wifiInfo.isConnected;
}

void ESP8266_Enable(void)
{
    g_ESP8266_Handle.enabled = 1;
}

void ESP8266_Disable(void)
{
    g_ESP8266_Handle.enabled = 0;
}

void ESP8266_ConfigureWiFi(const char* ssid, const char* password)
{
    if (ssid == NULL || password == NULL)
    {
        return;
    }
    
    strncpy(g_ESP8266_Handle.wifiInfo.ssid, ssid, ESP8266_WIFI_SSID_MAX_LEN);
    strncpy(g_ESP8266_Handle.wifiInfo.password, password, ESP8266_WIFI_PASS_MAX_LEN);
}

void ESP8266_ConfigureServer(const char* host, uint16_t port, const char* path)
{
    if (host == NULL || path == NULL)
    {
        return;
    }
    
    strncpy(g_ESP8266_Handle.serverInfo.host, host, ESP8266_API_HOST_MAX_LEN);
    g_ESP8266_Handle.serverInfo.port = port;
    strncpy(g_ESP8266_Handle.serverInfo.path, path, ESP8266_API_PATH_MAX_LEN);
}
