#include "gpio_config.h"

static __IO uint32_t uwTick;

void Delay_ms(uint32_t ms)
{
    uint32_t start = uwTick;
    while ((uwTick - start) < ms);
}

void Delay_us(uint32_t us)
{
    uint32_t i;
    for (i = 0; i < us * 8; i++);
}

void SysTick_Handler(void)
{
    uwTick++;
}

void GPIO_Configuration(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    RCC_APB2PeriphClockCmd(RELAY_VALVE_CLK | MOTOR_ROLLING_UP_CLK | MOTOR_ROLLING_DOWN_CLK | LED_STATUS_CLK, ENABLE);
    RCC_APB2PeriphClockCmd(DHT22_CLK | BH1750_SCL_CLK | BH1750_SDA_CLK | EEPROM_SCL_CLK | EEPROM_SDA_CLK, ENABLE);
    RCC_APB2PeriphClockCmd(USART_CO2_TX_CLK | USART_CO2_RX_CLK | USART_HMI_TX_CLK | USART_HMI_RX_CLK, ENABLE);
    
    GPIO_InitStructure.GPIO_Pin = RELAY_VALVE_PIN | MOTOR_ROLLING_UP_PIN | MOTOR_ROLLING_DOWN_PIN | LED_STATUS_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(RELAY_VALVE_PORT, &GPIO_InitStructure);
    
    GPIO_ResetBits(RELAY_VALVE_PORT, RELAY_VALVE_PIN);
    GPIO_ResetBits(MOTOR_ROLLING_UP_PORT, MOTOR_ROLLING_UP_PIN);
    GPIO_ResetBits(MOTOR_ROLLING_DOWN_PORT, MOTOR_ROLLING_DOWN_PIN);
    GPIO_SetBits(LED_STATUS_PORT, LED_STATUS_PIN);
    
    GPIO_InitStructure.GPIO_Pin = BH1750_SCL_PIN | BH1750_SDA_PIN | EEPROM_SCL_PIN | EEPROM_SDA_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;
    GPIO_Init(BH1750_SCL_PORT, &GPIO_InitStructure);
    GPIO_Init(EEPROM_SCL_PORT, &GPIO_InitStructure);
    
    GPIO_SetBits(BH1750_SCL_PORT, BH1750_SCL_PIN);
    GPIO_SetBits(BH1750_SDA_PORT, BH1750_SDA_PIN);
    GPIO_SetBits(EEPROM_SCL_PORT, EEPROM_SCL_PIN);
    GPIO_SetBits(EEPROM_SDA_PORT, EEPROM_SDA_PIN);
    
    GPIO_InitStructure.GPIO_Pin = USART_CO2_TX_PIN | USART_HMI_TX_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(USART_CO2_TX_PORT, &GPIO_InitStructure);
    GPIO_Init(USART_HMI_TX_PORT, &GPIO_InitStructure);
    
    GPIO_InitStructure.GPIO_Pin = USART_CO2_RX_PIN | USART_HMI_RX_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(USART_CO2_RX_PORT, &GPIO_InitStructure);
    GPIO_Init(USART_HMI_RX_PORT, &GPIO_InitStructure);
    
    GPIO_InitStructure.GPIO_Pin = DHT22_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(DHT22_PORT, &GPIO_InitStructure);
    GPIO_SetBits(DHT22_PORT, DHT22_PIN);
}
