#ifndef __GPIO_CONFIG_H
#define __GPIO_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f10x.h"

#define RELAY_VALVE_PORT        GPIOC
#define RELAY_VALVE_PIN         GPIO_Pin_0
#define RELAY_VALVE_CLK         RCC_APB2Periph_GPIOC

#define MOTOR_ROLLING_UP_PORT   GPIOC
#define MOTOR_ROLLING_UP_PIN    GPIO_Pin_1
#define MOTOR_ROLLING_UP_CLK    RCC_APB2Periph_GPIOC

#define MOTOR_ROLLING_DOWN_PORT GPIOC
#define MOTOR_ROLLING_DOWN_PIN  GPIO_Pin_2
#define MOTOR_ROLLING_DOWN_CLK  RCC_APB2Periph_GPIOC

#define DHT22_PORT              GPIOA
#define DHT22_PIN               GPIO_Pin_0
#define DHT22_CLK               RCC_APB2Periph_GPIOA

#define BH1750_SCL_PORT         GPIOB
#define BH1750_SCL_PIN          GPIO_Pin_6
#define BH1750_SCL_CLK          RCC_APB2Periph_GPIOB

#define BH1750_SDA_PORT         GPIOB
#define BH1750_SDA_PIN          GPIO_Pin_7
#define BH1750_SDA_CLK          RCC_APB2Periph_GPIOB

#define EEPROM_SCL_PORT         GPIOB
#define EEPROM_SCL_PIN          GPIO_Pin_10
#define EEPROM_SCL_CLK          RCC_APB2Periph_GPIOB

#define EEPROM_SDA_PORT         GPIOB
#define EEPROM_SDA_PIN          GPIO_Pin_11
#define EEPROM_SDA_CLK          RCC_APB2Periph_GPIOB

#define LED_STATUS_PORT         GPIOC
#define LED_STATUS_PIN          GPIO_Pin_13
#define LED_STATUS_CLK          RCC_APB2Periph_GPIOC

#define USART_CO2               USART2
#define USART_CO2_CLK           RCC_APB1Periph_USART2
#define USART_CO2_TX_PORT       GPIOA
#define USART_CO2_TX_PIN        GPIO_Pin_2
#define USART_CO2_TX_CLK        RCC_APB2Periph_GPIOA
#define USART_CO2_RX_PORT       GPIOA
#define USART_CO2_RX_PIN        GPIO_Pin_3
#define USART_CO2_RX_CLK        RCC_APB2Periph_GPIOA

#define USART_HMI               USART1
#define USART_HMI_CLK           RCC_APB2Periph_USART1
#define USART_HMI_TX_PORT       GPIOA
#define USART_HMI_TX_PIN        GPIO_Pin_9
#define USART_HMI_TX_CLK        RCC_APB2Periph_GPIOA
#define USART_HMI_RX_PORT       GPIOA
#define USART_HMI_RX_PIN        GPIO_Pin_10
#define USART_HMI_RX_CLK        RCC_APB2Periph_GPIOA

void GPIO_Configuration(void);
void Delay_ms(uint32_t ms);
void Delay_us(uint32_t us);

#ifdef __cplusplus
}
#endif

#endif
