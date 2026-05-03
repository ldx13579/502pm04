#include "mhz19.h"
#include "gpio_config.h"

#define USART_CO2_TIMEOUT    500

static uint8_t MH_Z19_CalcChecksum(uint8_t* data)
{
    uint8_t i, checksum = 0;
    
    for (i = 1; i < 8; i++)
    {
        checksum += data[i];
    }
    
    checksum = 0xFF - checksum + 1;
    return checksum;
}

void MH_Z19_Init(void)
{
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;
    
    RCC_APB1PeriphClockCmd(USART_CO2_CLK, ENABLE);
    
    USART_InitStructure.USART_BaudRate = 9600;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    
    USART_Init(USART_CO2, &USART_InitStructure);
    USART_Cmd(USART_CO2, ENABLE);
    
    NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
    
    USART_ITConfig(USART_CO2, USART_IT_RXNE, ENABLE);
}

void MH_Z19_SendCmd(uint8_t* cmd, uint8_t len)
{
    uint8_t i;
    
    for (i = 0; i < len; i++)
    {
        while (USART_GetFlagStatus(USART_CO2, USART_FLAG_TXE) == RESET);
        USART_SendData(USART_CO2, cmd[i]);
    }
}

uint8_t MH_Z19_Read(MH_Z19_Data_t* data)
{
    uint8_t cmd[9] = {0xFF, 0x01, 0x86, 0x00, 0x00, 0x00, 0x00, 0x00, 0x79};
    uint8_t rx_buf[9];
    uint8_t i, checksum;
    uint32_t timeout;
    
    MH_Z19_SendCmd(cmd, 9);
    
    for (i = 0; i < 9; i++)
    {
        timeout = USART_CO2_TIMEOUT * 10;
        while (USART_GetFlagStatus(USART_CO2, USART_FLAG_RXNE) == RESET && timeout > 0)
        {
            timeout--;
            Delay_us(10);
        }
        
        if (timeout == 0)
            return 1;
        
        rx_buf[i] = USART_ReceiveData(USART_CO2);
    }
    
    checksum = MH_Z19_CalcChecksum(rx_buf);
    if (rx_buf[8] != checksum)
        return 2;
    
    data->co2 = (uint16_t)rx_buf[2] * 256 + rx_buf[3];
    data->temperature = rx_buf[4] - 40;
    data->status = rx_buf[5];
    
    return 0;
}

void MH_Z19_CalibrateZero(void)
{
    uint8_t cmd[9] = {0xFF, 0x01, 0x87, 0x00, 0x00, 0x00, 0x00, 0x00, 0x78};
    MH_Z19_SendCmd(cmd, 9);
}

void MH_Z19_CalibrateSpan(uint16_t span)
{
    uint8_t cmd[9] = {0xFF, 0x01, 0x88, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    
    cmd[2] = (span >> 8) & 0xFF;
    cmd[3] = span & 0xFF;
    cmd[8] = MH_Z19_CalcChecksum(cmd);
    
    MH_Z19_SendCmd(cmd, 9);
}

void MH_Z19_SetAutoCalibration(uint8_t enable)
{
    uint8_t cmd[9] = {0xFF, 0x01, 0x79, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    
    cmd[3] = enable ? 0xA0 : 0x00;
    cmd[8] = MH_Z19_CalcChecksum(cmd);
    
    MH_Z19_SendCmd(cmd, 9);
}
