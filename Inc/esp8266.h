#ifndef __ESP8266_H
#define __ESP8266_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f10x.h"

#define ESP8266_USART              USART3
#define ESP8266_USART_CLK          RCC_APB1Periph_USART3
#define ESP8266_USART_IRQ          USART3_IRQn
#define ESP8266_USART_BAUDRATE     115200

#define ESP8266_TX_PORT            GPIOB
#define ESP8266_TX_PIN             GPIO_Pin_10
#define ESP8266_TX_CLK             RCC_APB2Periph_GPIOB

#define ESP8266_RX_PORT            GPIOB
#define ESP8266_RX_PIN             GPIO_Pin_11
#define ESP8266_RX_CLK             RCC_APB2Periph_GPIOB

#define ESP8266_RST_PORT           GPIOC
#define ESP8266_RST_PIN            GPIO_Pin_3
#define ESP8266_RST_CLK            RCC_APB2Periph_GPIOC

#define ESP8266_CHPD_PORT          GPIOC
#define ESP8266_CHPD_PIN           GPIO_Pin_4
#define ESP8266_CHPD_CLK           RCC_APB2Periph_GPIOC

#define ESP8266_TIMEOUT_MS         5000
#define ESP8266_CONNECT_TIMEOUT    10000
#define ESP8266_BUFFER_SIZE        512

#define ESP8266_WIFI_SSID_MAX_LEN  32
#define ESP8266_WIFI_PASS_MAX_LEN  64

#define ESP8266_API_URL_MAX_LEN    128
#define ESP8266_API_HOST_MAX_LEN   64
#define ESP8266_API_PATH_MAX_LEN   128

typedef enum {
    ESP8266_OK = 0,
    ESP8266_ERROR,
    ESP8266_TIMEOUT,
    ESP8266_NOT_FOUND,
    ESP8266_CONNECT_FAILED,
    ESP8266_SEND_FAILED,
    ESP8266_NO_DATA
} ESP8266_Status_t;

typedef enum {
    ESP8266_STA_MODE = 1,
    ESP8266_AP_MODE = 2,
    ESP8266_STA_AP_MODE = 3
} ESP8266_WiFiMode_t;

typedef enum {
    ESP8266_CONN_TYPE_TCP = 0,
    ESP8266_CONN_TYPE_UDP = 1
} ESP8266_ConnType_t;

typedef enum {
    ESP8266_STATE_IDLE = 0,
    ESP8266_STATE_INIT,
    ESP8266_STATE_RESET,
    ESP8266_STATE_CONNECT_WIFI,
    ESP8266_STATE_WIFI_CONNECTED,
    ESP8266_STATE_CONNECT_SERVER,
    ESP8266_STATE_SERVER_CONNECTED,
    ESP8266_STATE_SEND_DATA,
    ESP8266_STATE_RECV_DATA,
    ESP8266_STATE_ERROR
} ESP8266_State_t;

typedef struct {
    char ssid[ESP8266_WIFI_SSID_MAX_LEN + 1];
    char password[ESP8266_WIFI_PASS_MAX_LEN + 1];
    uint8_t isConnected;
    int8_t rssi;
} ESP8266_WiFiInfo_t;

typedef struct {
    char host[ESP8266_API_HOST_MAX_LEN + 1];
    uint16_t port;
    char path[ESP8266_API_PATH_MAX_LEN + 1];
    char url[ESP8266_API_URL_MAX_LEN + 1];
    ESP8266_ConnType_t connType;
    uint8_t isConnected;
    uint8_t linkId;
} ESP8266_ServerInfo_t;

typedef struct {
    ESP8266_State_t state;
    ESP8266_WiFiInfo_t wifiInfo;
    ESP8266_ServerInfo_t serverInfo;
    uint32_t lastCmdTime;
    uint16_t rxDataLen;
    char rxBuffer[ESP8266_BUFFER_SIZE];
    uint8_t enabled;
} ESP8266_Handle_t;

extern ESP8266_Handle_t g_ESP8266_Handle;

void ESP8266_GPIO_Init(void);
void ESP8266_USART_Init(void);
void ESP8266_USART_IRQHandler(void);

ESP8266_Status_t ESP8266_Init(void);
ESP8266_Status_t ESP8266_Reset(void);
ESP8266_Status_t ESP8266_SetMode(ESP8266_WiFiMode_t mode);
ESP8266_Status_t ESP8266_ConnectWiFi(const char* ssid, const char* password);
ESP8266_Status_t ESP8266_DisconnectWiFi(void);
ESP8266_Status_t ESP8266_CheckWiFiStatus(uint8_t* isConnected);

ESP8266_Status_t ESP8266_StartConnection(uint8_t linkId, ESP8266_ConnType_t type, 
                                             const char* host, uint16_t port);
ESP8266_Status_t ESP8266_CloseConnection(uint8_t linkId);
ESP8266_Status_t ESP8266_SendData(uint8_t linkId, const char* data, uint16_t len);
ESP8266_Status_t ESP8266_ReceiveData(uint8_t linkId, char* buffer, 
                                        uint16_t maxLen, uint16_t* actualLen, 
                                        uint32_t timeout);

ESP8266_Status_t ESP8266_HTTP_GET(const char* host, uint16_t port, const char* path,
                                     char* response, uint16_t maxResponseLen,
                                     uint16_t* responseLen, uint32_t timeout);

ESP8266_Status_t ESP8266_SendCommand(const char* cmd, const char* expectedResponse,
                                        char* responseBuffer, uint16_t maxResponseLen,
                                        uint32_t timeout);

void ESP8266_Process(void);
void ESP8266_ClearRxBuffer(void);
uint8_t ESP8266_IsAvailable(void);
void ESP8266_Enable(void);
void ESP8266_Disable(void);
void ESP8266_ConfigureWiFi(const char* ssid, const char* password);
void ESP8266_ConfigureServer(const char* host, uint16_t port, const char* path);

#ifdef __cplusplus
}
#endif

#endif
