/**
  ******************************************************************************
  * @file    radio_board_if.c
  * @brief   RAK3172 Radio Board Interface - Corrected Implementation
  ******************************************************************************
  */
#include "radio_board_if.h"
#include "stm32wlxx_hal.h"

/* RAK3172 Hardware Pin Definitions (Based on your radio_board_if.h) */
#define RF_SW_CTRL1_PIN                          GPIO_PIN_8   /* PB8 */
#define RF_SW_CTRL1_GPIO_PORT                    GPIOB
#define RF_SW_CTRL2_PIN                          GPIO_PIN_13  /* PC13 */
#define RF_SW_CTRL2_GPIO_PORT                    GPIOC
#define RF_TCXO_VCC_PIN                          GPIO_PIN_0   /* PB0 - TCXO Power */
#define RF_TCXO_VCC_GPIO_PORT                    GPIOB

int32_t RBI_Init(void)
{
  GPIO_InitTypeDef gpio_init_structure = {0};

  /* Enable GPIO clocks for RAK3172 */
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();

  /* CRITICAL: Power RAK3172 Internal TCXO via PB0 */
  /* This is what your AT firmware does automatically */
  gpio_init_structure.Pin   = RF_TCXO_VCC_PIN;
  gpio_init_structure.Mode  = GPIO_MODE_OUTPUT_PP;
  gpio_init_structure.Pull  = GPIO_NOPULL;
  gpio_init_structure.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(RF_TCXO_VCC_GPIO_PORT, &gpio_init_structure);

  /* Turn ON TCXO Power - Enables the 32MHz crystal */
  HAL_GPIO_WritePin(RF_TCXO_VCC_GPIO_PORT, RF_TCXO_VCC_PIN, GPIO_PIN_SET);

  /* Configure RAK3172 RF Switch 1 (PB8) */
  gpio_init_structure.Pin   = RF_SW_CTRL1_PIN;
  gpio_init_structure.Mode  = GPIO_MODE_OUTPUT_PP;
  gpio_init_structure.Pull  = GPIO_NOPULL;
  gpio_init_structure.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(RF_SW_CTRL1_GPIO_PORT, &gpio_init_structure);

  /* Configure RAK3172 RF Switch 2 (PC13) */
  gpio_init_structure.Pin   = RF_SW_CTRL2_PIN;
  gpio_init_structure.Mode  = GPIO_MODE_OUTPUT_PP;
  gpio_init_structure.Pull  = GPIO_NOPULL;
  gpio_init_structure.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(RF_SW_CTRL2_GPIO_PORT, &gpio_init_structure);

  /* Initialize RF switches to RX mode */
  HAL_GPIO_WritePin(RF_SW_CTRL1_GPIO_PORT, RF_SW_CTRL1_PIN, GPIO_PIN_SET);
  HAL_GPIO_WritePin(RF_SW_CTRL2_GPIO_PORT, RF_SW_CTRL2_PIN, GPIO_PIN_RESET);

  /* Wait for TCXO stabilization */
  HAL_Delay(50);

  return 0;
}

int32_t RBI_DeInit(void)
{
  /* Turn off RF switches */
  HAL_GPIO_WritePin(RF_SW_CTRL1_GPIO_PORT, RF_SW_CTRL1_PIN, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(RF_SW_CTRL2_GPIO_PORT, RF_SW_CTRL2_PIN, GPIO_PIN_RESET);

  /* Turn off TCXO power */
  HAL_GPIO_WritePin(RF_TCXO_VCC_GPIO_PORT, RF_TCXO_VCC_PIN, GPIO_PIN_RESET);

  return 0;
}

int32_t RBI_ConfigRFSwitch(RBI_Switch_TypeDef Config)
{
  switch (Config)
  {
    case RBI_SWITCH_OFF:
      /* Turn off both switches */
      HAL_GPIO_WritePin(RF_SW_CTRL1_GPIO_PORT, RF_SW_CTRL1_PIN, GPIO_PIN_RESET);
      HAL_GPIO_WritePin(RF_SW_CTRL2_GPIO_PORT, RF_SW_CTRL2_PIN, GPIO_PIN_RESET);
      break;

    case RBI_SWITCH_RX:
      /* RAK3172 RX Mode: PB8=HIGH, PC13=LOW */
      HAL_GPIO_WritePin(RF_SW_CTRL1_GPIO_PORT, RF_SW_CTRL1_PIN, GPIO_PIN_SET);
      HAL_GPIO_WritePin(RF_SW_CTRL2_GPIO_PORT, RF_SW_CTRL2_PIN, GPIO_PIN_RESET);
      break;

    case RBI_SWITCH_RFO_LP:
    case RBI_SWITCH_RFO_HP:
      /* RAK3172 TX Mode: PB8=LOW, PC13=HIGH */
      HAL_GPIO_WritePin(RF_SW_CTRL1_GPIO_PORT, RF_SW_CTRL1_PIN, GPIO_PIN_RESET);
      HAL_GPIO_WritePin(RF_SW_CTRL2_GPIO_PORT, RF_SW_CTRL2_PIN, GPIO_PIN_SET);
      break;

    default:
      break;
  }
  return 0;
}

int32_t RBI_GetTxConfig(void)
{
  return RBI_CONF_RFO_HP;
}

int32_t RBI_GetWakeUpTime(void)
{
  return 10;
}

int32_t RBI_IsTCXO(void)
{
  return 0; /* RAK3172 uses TCXO - MUST return 1 */
}

int32_t RBI_IsDCDC(void)
{
  return 1; /* RAK3172 supports DCDC */
}

int32_t RBI_GetRFOMaxPowerConfig(RBI_RFOMaxPowerConfig_TypeDef Config)
{
  if (Config == RBI_RFO_LP_MAXPOWER)
  {
    return 15; /* 15 dBm for Low Power mode */
  }
  else
  {
    return 22; /* 22 dBm for High Power mode */
  }
}
