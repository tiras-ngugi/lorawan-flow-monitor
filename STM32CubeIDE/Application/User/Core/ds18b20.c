#include "ds18b20.h"

// We'll use DWT for microsecond delays (like you did for DHT)
static void DWT_Init(void)
{
  if (!(CoreDebug->DEMCR & CoreDebug_DEMCR_TRCENA_Msk))
  {
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
  }
}

static void ow_delay_us(uint32_t us)
{
  uint32_t start = DWT->CYCCNT;
  uint32_t cycles = us * (SystemCoreClock / 1000000UL);
  while ((DWT->CYCCNT - start) < cycles) ;
}

// 1-Wire primitives (open-drain line, external pullup)

static void ow_line_low(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  GPIO_InitStruct.Pin = GPIO_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOx, &GPIO_InitStruct);
  HAL_GPIO_WritePin(GPIOx, GPIO_Pin, GPIO_PIN_RESET);
}

static void ow_line_release(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  GPIO_InitStruct.Pin = GPIO_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOx, &GPIO_InitStruct);
  HAL_GPIO_WritePin(GPIOx, GPIO_Pin, GPIO_PIN_SET);
}

static GPIO_PinState ow_read_pin(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin)
{
  return HAL_GPIO_ReadPin(GPIOx, GPIO_Pin);
}

// Reset pulse, returns 1 if presence detected, 0 otherwise
static int ow_reset(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin)
{
  uint8_t presence = 0;

  ow_line_low(GPIOx, GPIO_Pin);
  ow_delay_us(480);       // reset low time

  ow_line_release(GPIOx, GPIO_Pin);
  ow_delay_us(70);        // wait before presence sample

  if (ow_read_pin(GPIOx, GPIO_Pin) == GPIO_PIN_RESET)
  {
    presence = 1; // sensor pulled line low
  }

  // wait for end of presence pulse
  ow_delay_us(410);

  return presence;
}

static void ow_write_bit(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin, uint8_t bit)
{
  ow_line_low(GPIOx, GPIO_Pin);

  if (bit)
  {
    ow_delay_us(10);                  // write '1' slot: release early
    ow_line_release(GPIOx, GPIO_Pin);
    ow_delay_us(55);
  }
  else
  {
    ow_delay_us(65);                  // write '0' slot: keep low longer
    ow_line_release(GPIOx, GPIO_Pin);
    ow_delay_us(5);
  }
}

static uint8_t ow_read_bit(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin)
{
  uint8_t bit;

  ow_line_low(GPIOx, GPIO_Pin);
  ow_delay_us(3);                     // brief low
  ow_line_release(GPIOx, GPIO_Pin);
  ow_delay_us(10);                    // sample time
  bit = (ow_read_pin(GPIOx, GPIO_Pin) == GPIO_PIN_SET) ? 1 : 0;
  ow_delay_us(50);                    // rest of timeslot

  return bit;
}

static void ow_write_byte(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin, uint8_t byte)
{
  for (int i = 0; i < 8; i++)
  {
    ow_write_bit(GPIOx, GPIO_Pin, byte & 0x01);
    byte >>= 1;
  }
}

static uint8_t ow_read_byte(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin)
{
  uint8_t byte = 0;

  for (int i = 0; i < 8; i++)
  {
    uint8_t bit = ow_read_bit(GPIOx, GPIO_Pin);
    byte >>= 1;
    if (bit)
    {
      byte |= 0x80;
    }
  }

  return byte;
}

DS18B20_Status_t DS18B20_ReadTemperature(GPIO_TypeDef *GPIOx,
                                         uint16_t GPIO_Pin,
                                         float *temperature_c)
{
  uint8_t scratchpad[9];
  int16_t raw_temp;

  if (temperature_c == NULL)
  {
    return DS18B20_ERROR;
  }

  DWT_Init();

  // Reset & presence
  if (!ow_reset(GPIOx, GPIO_Pin))
  {
    return DS18B20_ERROR;
  }

  // Skip ROM (single device), start temperature conversion
  ow_write_byte(GPIOx, GPIO_Pin, 0xCC); // SKIP ROM
  ow_write_byte(GPIOx, GPIO_Pin, 0x44); // CONVERT T

  // Max conversion time for 12-bit: 750 ms
  HAL_Delay(750);

  // Reset & presence again to read scratchpad
  if (!ow_reset(GPIOx, GPIO_Pin))
  {
    return DS18B20_ERROR;
  }

  ow_write_byte(GPIOx, GPIO_Pin, 0xCC); // SKIP ROM
  ow_write_byte(GPIOx, GPIO_Pin, 0xBE); // READ SCRATCHPAD

  for (int i = 0; i < 9; i++)
  {
    scratchpad[i] = ow_read_byte(GPIOx, GPIO_Pin);
  }

  // TODO: could verify CRC (scratchpad[8])

  raw_temp = (int16_t)((scratchpad[1] << 8) | scratchpad[0]); // 1/16 °C

  // Convert to °C float
  *temperature_c = raw_temp / 16.0f;

  return DS18B20_OK;
}
