// SKR 3 EZ: crystal-derived clocks for both processor variants, without an LSE crystal.
#include <Arduino.h>
#include "../../Constants.h"
#include "../../../Config.h"

#if defined(BTT_SKR3_EZ) && PINMAP == BTT_SKR3_EZ && (defined(STM32H743xx) || defined(STM32H723xx))

#if HSE_VALUE != 25000000
  #error "SKR 3 EZ requires HSE_VALUE=25000000 for its onboard crystal."
#endif

// Overrides the weak STM32duino generic-variant clock routine before setup().
extern "C" void SystemClock_Config(void) {
  RCC_OscInitTypeDef osc = {};
  RCC_ClkInitTypeDef bus = {};
  RCC_PeriphCLKInitTypeDef peripheral = {};

  HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);
  while (!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  osc.HSEState = RCC_HSE_ON;
  osc.PLL.PLLState = RCC_PLL_ON;
  osc.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  osc.PLL.PLLM = 5;
  osc.PLL.PLLN = 96;
  osc.PLL.PLLP = 1;   // 25 MHz / 5 * 96 = 480 MHz system clock
  osc.PLL.PLLQ = 10;  // 48 MHz USB clock from the same crystal
  osc.PLL.PLLR = 10;
  osc.PLL.PLLRGE = RCC_PLL1VCIRANGE_2;
  osc.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  if (HAL_RCC_OscConfig(&osc) != HAL_OK) Error_Handler();

  bus.ClockType = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK |
                  RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2 |
                  RCC_CLOCKTYPE_D3PCLK1 | RCC_CLOCKTYPE_D1PCLK1;
  bus.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  bus.SYSCLKDivider = RCC_SYSCLK_DIV1;
  bus.AHBCLKDivider = RCC_HCLK_DIV2;  // 240 MHz
  bus.APB1CLKDivider = RCC_APB1_DIV2;
  bus.APB2CLKDivider = RCC_APB2_DIV2;
  bus.APB3CLKDivider = RCC_APB3_DIV2;
  bus.APB4CLKDivider = RCC_APB4_DIV2;
  if (HAL_RCC_ClockConfig(&bus, FLASH_LATENCY_4) != HAL_OK) Error_Handler();

  peripheral.PeriphClockSelection = RCC_PERIPHCLK_USB | RCC_PERIPHCLK_ADC |
                                    RCC_PERIPHCLK_USART16 | RCC_PERIPHCLK_USART234578 |
                                    RCC_PERIPHCLK_I2C123 | RCC_PERIPHCLK_I2C4 |
                                    RCC_PERIPHCLK_SPI123 | RCC_PERIPHCLK_SPI45 | RCC_PERIPHCLK_SPI6;
  // 25 MHz / 15 * 96 / 2 = 80 MHz ADC kernel clock.
  peripheral.PLL2.PLL2M = 15;
  peripheral.PLL2.PLL2N = 96;
  peripheral.PLL2.PLL2P = 2;
  peripheral.PLL2.PLL2Q = 2;
  peripheral.PLL2.PLL2R = 2;
  peripheral.PLL2.PLL2RGE = RCC_PLL2VCIRANGE_0;
  peripheral.PLL2.PLL2VCOSEL = RCC_PLL2VCOMEDIUM;
  peripheral.UsbClockSelection = RCC_USBCLKSOURCE_PLL;
  peripheral.AdcClockSelection = RCC_ADCCLKSOURCE_PLL2;
  #if defined(STM32H723xx)
    peripheral.Usart16ClockSelection = RCC_USART16910CLKSOURCE_D2PCLK2;
    peripheral.I2c123ClockSelection = RCC_I2C1235CLKSOURCE_D2PCLK1;
  #else
    peripheral.Usart16ClockSelection = RCC_USART16CLKSOURCE_D2PCLK2;
    peripheral.I2c123ClockSelection = RCC_I2C123CLKSOURCE_D2PCLK1;
  #endif
  peripheral.Usart234578ClockSelection = RCC_USART234578CLKSOURCE_D2PCLK1;
  peripheral.I2c4ClockSelection = RCC_I2C4CLKSOURCE_D3PCLK1;
  peripheral.Spi123ClockSelection = RCC_SPI123CLKSOURCE_PLL;
  peripheral.Spi45ClockSelection = RCC_SPI45CLKSOURCE_D2PCLK1;
  peripheral.Spi6ClockSelection = RCC_SPI6CLKSOURCE_D3PCLK1;
  if (HAL_RCCEx_PeriphCLKConfig(&peripheral) != HAL_OK) Error_Handler();
}

#endif
