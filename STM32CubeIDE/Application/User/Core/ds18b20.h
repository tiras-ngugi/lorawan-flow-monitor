#ifndef DS18B20_H
#define DS18B20_H

#include "main.h"

typedef enum
{
  DS18B20_OK = 0,
  DS18B20_ERROR = 1,
} DS18B20_Status_t;

/**
 * @brief Read temperature from a single DS18B20 on 1-Wire line.
 *        Uses "Skip ROM" (assumes only one sensor on the bus).
 * @param GPIOx  GPIO port (e.g. GPIOB)
 * @param GPIO_Pin GPIO pin (e.g. GPIO_PIN_5)
 * @param temperature_c pointer to float; on success holds °C
 * @retval DS18B20_Status_t
 */
DS18B20_Status_t DS18B20_ReadTemperature(GPIO_TypeDef *GPIOx,
                                         uint16_t GPIO_Pin,
                                         float *temperature_c);

#endif /* DS18B20_H */
