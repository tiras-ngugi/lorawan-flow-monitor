/*
 * dht22.c - DHT11/DHT22 Driver Implementation
 *
 *  Created on: Dec 16, 2025
 *      Author: tngug
 */

#include "dht22.h"
#include "sys_app.h"

// Enable DWT cycle counter for microsecond delays
static void DWT_Init(void)
{
    if (!(CoreDebug->DEMCR & CoreDebug_DEMCR_TRCENA_Msk)) {
        CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
        DWT->CYCCNT = 0;
        DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    }
}

// Microsecond delay using DWT
static void delay_us(uint32_t us)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t cycles = us * (SystemCoreClock / 1000000);
    while ((DWT->CYCCNT - start) < cycles);
}

// Set GPIO as output
static void set_output(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = GPIO_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOx, &GPIO_InitStruct);
}

// Set GPIO as input
static void set_input(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = GPIO_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOx, &GPIO_InitStruct);
}

// Read DHT11/DHT22 sensor
DHT_Status_t DHT_Read(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin, DHT_Data_t* data)
{
    uint8_t raw[5] = {0};
    uint32_t timeout;

    DWT_Init();

    // Send start signal
    set_output(GPIOx, GPIO_Pin);
    HAL_GPIO_WritePin(GPIOx, GPIO_Pin, GPIO_PIN_RESET);
    HAL_Delay(18);  // DHT11 needs 18ms, DHT22 needs 1ms minimum

    set_input(GPIOx, GPIO_Pin);
    delay_us(40);

    // Wait for sensor response
    timeout = 100;
    while (HAL_GPIO_ReadPin(GPIOx, GPIO_Pin) == GPIO_PIN_SET && timeout--);
    if (timeout == 0) return DHT_ERROR_TIMEOUT;

    timeout = 100;
    while (HAL_GPIO_ReadPin(GPIOx, GPIO_Pin) == GPIO_PIN_RESET && timeout--);
    if (timeout == 0) return DHT_ERROR_TIMEOUT;

    timeout = 100;
    while (HAL_GPIO_ReadPin(GPIOx, GPIO_Pin) == GPIO_PIN_SET && timeout--);
    if (timeout == 0) return DHT_ERROR_TIMEOUT;

    // Read 40 bits
    for (int i = 0; i < 40; i++) {
        timeout = 100;
        while (HAL_GPIO_ReadPin(GPIOx, GPIO_Pin) == GPIO_PIN_RESET && timeout--);
        if (timeout == 0) return DHT_ERROR_TIMEOUT;

        delay_us(30);

        if (HAL_GPIO_ReadPin(GPIOx, GPIO_Pin) == GPIO_PIN_SET) {
            raw[i / 8] |= (1 << (7 - (i % 8)));
        }

        timeout = 100;
        while (HAL_GPIO_ReadPin(GPIOx, GPIO_Pin) == GPIO_PIN_SET && timeout--);
    }

    // Verify checksum
    uint8_t sum = (raw[0] + raw[1] + raw[2] + raw[3]) & 0xFF;
    if (raw[4] != sum)
    {
        APP_LOG(TS_ON, VLEVEL_M,
                "DHT raw: %02X %02X %02X %02X %02X (sum=%02X)\r\n",
                raw[0], raw[1], raw[2], raw[3], raw[4], sum);
        return DHT_ERROR_CHECKSUM;
    }


    // Decode as DHT11
    data->humidity    = raw[0] + raw[1] / 10.0f;
    data->temperature = raw[2] + raw[3] / 10.0f;

    return DHT_OK;

}
