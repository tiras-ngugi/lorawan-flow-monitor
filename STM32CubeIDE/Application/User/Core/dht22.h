/*
 * dht22.h - DHT11/DHT22 Temperature & Humidity Sensor Driver
 *
 *  Created on: Dec 16, 2025
 *      Author: tngug
 */

#ifndef APPLICATION_DHT22_H_
#define APPLICATION_DHT22_H_

#include "main.h"
#include <stdbool.h>

// DHT status codes
typedef enum {
    DHT_OK = 0,
    DHT_ERROR_TIMEOUT,
    DHT_ERROR_CHECKSUM
} DHT_Status_t;

// DHT data structure
typedef struct {
    float temperature;  // Celsius
    float humidity;     // Percent
} DHT_Data_t;

// Function prototype
DHT_Status_t DHT_Read(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin, DHT_Data_t* data);

#endif /* APPLICATION_DHT22_H_ */
