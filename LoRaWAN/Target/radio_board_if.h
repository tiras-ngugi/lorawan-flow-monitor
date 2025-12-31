#ifndef RADIO_BOARD_IF_H
#define RADIO_BOARD_IF_H

#ifdef __cplusplus
extern "C" {
#endif

#include "platform.h"
#include "stm32wlxx_hal.h"

/* RAK3172 Hardware Configuration */
#define MX_NUCLEO_WL55JC1           1
#define RAK3172_RF_CHANNEL_SWITCH   1

/* RF Switch GPIO Pins */
#define RF_SW_CTRL1_PIN                          GPIO_PIN_8
#define RF_SW_CTRL1_GPIO_PORT                    GPIOB
#define RF_SW_CTRL1_GPIO_CLK_ENABLE()            __HAL_RCC_GPIOB_CLK_ENABLE()

#define RF_SW_CTRL2_PIN                          GPIO_PIN_13
#define RF_SW_CTRL2_GPIO_PORT                    GPIOC
#define RF_SW_CTRL2_GPIO_CLK_ENABLE()            __HAL_RCC_GPIOC_CLK_ENABLE()

/* TCXO Power Control (Critical) */
#define RF_TCXO_VCC_PIN                          GPIO_PIN_0
#define RF_TCXO_VCC_GPIO_PORT                    GPIOB
#define RF_TCXO_VCC_CLK_ENABLE()                 __HAL_RCC_GPIOB_CLK_ENABLE()

/* Hardware Capabilities */
#define IS_TCXO_SUPPORTED           0U
#define IS_DCDC_SUPPORTED           1U
#define RF_WAKEUP_TIME              10U

/* Configuration Constants */
#define RBI_CONF_RFO_LP_HP  0
#define RBI_CONF_RFO_LP     1
#define RBI_CONF_RFO_HP     2
#define RBI_CONF_RFO        RBI_CONF_RFO_HP

/* Type Definitions */
typedef enum
{
    RBI_SWITCH_OFF    = 0,
    RBI_SWITCH_RX     = 1,
    RBI_SWITCH_RFO_LP = 2,
    RBI_SWITCH_RFO_HP = 3,
} RBI_Switch_TypeDef;

typedef enum
{
    RBI_RFO_LP_MAXPOWER = 0,
    RBI_RFO_HP_MAXPOWER = 1,
} RBI_RFOMaxPowerConfig_TypeDef;

/* Function Declarations */
int32_t RBI_Init(void);
int32_t RBI_DeInit(void);
int32_t RBI_ConfigRFSwitch(RBI_Switch_TypeDef Config);
int32_t RBI_GetTxConfig(void);
int32_t RBI_GetWakeUpTime(void);
int32_t RBI_IsTCXO(void);
int32_t RBI_IsDCDC(void);
int32_t RBI_GetRFOMaxPowerConfig(RBI_RFOMaxPowerConfig_TypeDef Config);

#ifdef __cplusplus
}
#endif

#endif /* RADIO_BOARD_IF_H */
