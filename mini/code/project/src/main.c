/* add user code begin Header */
/**
  **************************************************************************
  * @file     main.c
  * @brief    main program
  **************************************************************************
  *                       Copyright notice & Disclaimer
  *
  * The software Board Support Package (BSP) that is made available to
  * download from Artery official website is the copyrighted work of Artery.
  * Artery authorizes customers to use, copy, and distribute the BSP
  * software and its related documentation for the purpose of design and
  * development in conjunction with Artery microcontrollers. Use of the
  * software is governed by this copyright notice and the following disclaimer.
  *
  * THIS SOFTWARE IS PROVIDED ON "AS IS" BASIS WITHOUT WARRANTIES,
  * GUARANTEES OR REPRESENTATIONS OF ANY KIND. ARTERY EXPRESSLY DISCLAIMS,
  * TO THE FULLEST EXTENT PERMITTED BY LAW, ALL EXPRESS, IMPLIED OR
  * STATUTORY OR OTHER WARRANTIES, GUARANTEES OR REPRESENTATIONS,
  * INCLUDING BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY,
  * FITNESS FOR A PARTICULAR PURPOSE, OR NON-INFRINGEMENT.
  *
  **************************************************************************
  */
/* add user code end Header */

/* Includes ------------------------------------------------------------------*/
#include "at32l021_wk_config.h"
#include "wk_adc.h"
#include "wk_ertc.h"
#include "wk_pwc.h"
#include "wk_spi.h"
#include "wk_tmr.h"
#include "wk_usart.h"
#include "wk_dma.h"
#include "wk_gpio.h"
#include "wk_system.h"

/* private includes ----------------------------------------------------------*/
/* add user code begin private includes */
#include <tgmath.h>

#include "at32l021_int.h"
#include "ws2812.h"
/* add user code end private includes */

/* private typedef -----------------------------------------------------------*/
/* add user code begin private typedef */

/* add user code end private typedef */

/* private define ------------------------------------------------------------*/
/* add user code begin private define */
typedef enum {
  MODE_BRIGHTNESS, // 亮度调节模式
  MODE_COLOR_TEMP // 色温调节模式
} control_mode_t;

typedef enum {
  KEY_UP,
  KEY_DOWN
} key_state_t;

/* add user code end private define */

/* private macro -------------------------------------------------------------*/
/* add user code begin private macro */

/* add user code end private macro */

/* private variables ---------------------------------------------------------*/
/* add user code begin private variables */

/* add user code end private variables */

/* private function prototypes --------------------------------------------*/
/* add user code begin function prototypes */

/* add user code end function prototypes */

/* private user code ---------------------------------------------------------*/
/* add user code begin 0 */
uint8_t led_brightness = 0;
uint8_t led_warmness = 31;

// 色温查找表 (1000K - 15000K，64级)
// 基于黑体辐射和CIE颜色空间算法生成
// 该表使用Deepseek生成
static const tWs2812bCache_TypeDef cct_lut[64] = {
    // 1000K-2000K: 深红到橙红
    {255, 56, 0},    // 0: 1000K - 深红/火光
    {255, 71, 8},    // 1: 1100K
    {255, 86, 16},   // 2: 1200K
    {255, 101, 24},  // 3: 1300K
    {255, 116, 32},  // 4: 1400K
    {255, 131, 40},  // 5: 1500K - 烛光
    {255, 146, 48},  // 6: 1600K
    {255, 161, 56},  // 7: 1700K
    {255, 176, 64},  // 8: 1800K
    {255, 191, 72},  // 9: 1900K

    // 2000K-3000K: 暖白 (白炽灯范围)
    {255, 206, 80},  // 10: 2000K
    {255, 210, 88},  // 11: 2100K
    {255, 214, 96},  // 12: 2200K
    {255, 218, 104}, // 13: 2300K
    {255, 222, 112}, // 14: 2400K
    {255, 226, 120}, // 15: 2500K
    {255, 230, 128}, // 16: 2600K
    {255, 180, 110}, // 17: 2700K - 传统白炽灯
    {255, 190, 130}, // 18: 2800K
    {255, 200, 150}, // 19: 2900K

    // 3000K-4000K: 暖白到中性白
    {255, 210, 160}, // 20: 3000K - 暖白光LED
    {255, 220, 170}, // 21: 3100K
    {255, 230, 180}, // 22: 3200K
    {255, 240, 190}, // 23: 3300K
    {255, 245, 200}, // 24: 3400K
    {255, 250, 210}, // 25: 3500K
    {255, 255, 220}, // 26: 3600K
    {245, 250, 230}, // 27: 3700K
    {235, 245, 240}, // 28: 3800K
    {225, 240, 245}, // 29: 3900K

    // 4000K-5000K: 中性白 (日光范围)
    {215, 235, 250}, // 30: 4000K - 冷白光
    {205, 230, 255}, // 31: 4100K
    {195, 225, 255}, // 32: 4200K
    {185, 220, 255}, // 33: 4300K
    {175, 215, 255}, // 34: 4400K
    {165, 210, 255}, // 35: 4500K - 上午日光
    {155, 205, 255}, // 36: 4600K
    {145, 200, 255}, // 37: 4700K
    {135, 195, 255}, // 38: 4800K
    {125, 190, 255}, // 39: 4900K

    // 5000K-6000K: 冷白 (正午日光范围)
    {115, 185, 255}, // 40: 5000K - 正午日光
    {105, 180, 255}, // 41: 5100K
    {95,  175, 255}, // 42: 5200K
    {85,  170, 255}, // 43: 5300K
    {75,  165, 255}, // 44: 5400K
    {65,  160, 255}, // 45: 5500K
    {55,  155, 255}, // 46: 5600K
    {45,  150, 255}, // 47: 5700K
    {35,  145, 255}, // 48: 5800K
    {25,  140, 255}, // 49: 5900K

    // 6000K-8000K: 冷白到蓝白
    {15,  135, 255}, // 50: 6000K
    {10,  130, 250}, // 51: 6200K
    {5,   125, 245}, // 52: 6400K
    {0,   120, 240}, // 53: 6600K
    {0,   115, 235}, // 54: 6800K
    {0,   110, 230}, // 55: 7000K
    {0,   105, 225}, // 56: 7200K
    {0,   100, 220}, // 57: 7400K
    {0,   95,  215}, // 58: 7600K
    {0,   90,  210}, // 59: 7800K

    // 8000K-15000K: 蓝白 (阴天/阴影)
    {0,   85,  205}, // 60: 8000K
    {0,   80,  200}, // 61: 9000K
    {0,   75,  195}, // 62: 10000K
    {0,   70,  190}, // 63: 15000K
};
/* add user code end 0 */

/**
  * @brief main function.
  * @param  none
  * @retval none
  */
int main(void)
{
  /* add user code begin 1 */
  uint16_t adc_value;


  /* add user code end 1 */

  /* system clock config. */
  wk_system_clock_config();

  /* config periph clock. */
  wk_periph_clock_config();

  /* init pwc function. */
  wk_pwc_init();

  /* nvic config. */
  wk_nvic_config();

  /* timebase config. */
  wk_timebase_init();

  /* init gpio function. */
  wk_gpio_config();

  /* init adc1 function. */
  wk_adc1_init();

  /* init dma1 channel2 */
  wk_dma1_channel2_init();
  /* config dma channel transfer parameter */
  /* user need to modify define values DMAx_CHANNELy_XXX_BASE_ADDR and DMAx_CHANNELy_BUFFER_SIZE in at32xxx_wk_config.h */
  wk_dma_channel_config(DMA1_CHANNEL2, 
                        (uint32_t)&ADC1->odt, 
                        DMA1_CHANNEL2_MEMORY_BASE_ADDR, 
                        DMA1_CHANNEL2_BUFFER_SIZE);
  dma_channel_enable(DMA1_CHANNEL2, TRUE);

  /* init usart2 function. */
  wk_usart2_init();

  /* init spi1 function. */
  wk_spi1_init();

  /* init ertc function. */
  wk_ertc_init();

  /* init tmr1 function. */
  wk_tmr1_init();

  /* init tmr6 function. */
  wk_tmr6_init();

  /* add user code begin 2 */
  static control_mode_t g_control_mode = MODE_BRIGHTNESS;
  static key_state_t key_state = KEY_UP;
  static key_state_t key_state_last = KEY_UP;

  adc_ordinary_software_trigger_enable(ADC1, TRUE);

  ws2812_set_buffer_data_all(0, 0, 0);
  ws2812_update();
  /* add user code end 2 */

  while(1)
  {
    /* add user code begin 3 */
    key_state = (key_state_t) key_timer > 0;

    if (key_timer > 500) {
      g_control_mode = MODE_BRIGHTNESS;
      led_brightness = 0;
      led_warmness = 31;

      key_state_last = KEY_UP;

      ws2812_set_buffer_data_all(0, 0, 0);
      ws2812_update();

      wk_delay_ms(100);
      continue;
    }

    if (key_state != key_state_last && key_state != KEY_DOWN)
      // gpio_bits_toggle(GPIOB, GPIO_PINS_1);
      g_control_mode = !g_control_mode;
    key_state_last = key_state;

    if (adc_value - 40 < 330) {
      ws2812_set_buffer_data_all(0, 0, 0);
      ws2812_update();
      wk_delay_ms(1000);
      continue;
    }

    int8_t increment = (int16_t) tmr_counter_value_get(TMR1) / 4;

    if (increment) tmr_counter_value_set(TMR1, 0);
    else continue;

    switch (g_control_mode) {
      case MODE_BRIGHTNESS:
        if (led_brightness + increment >= 0 && led_brightness + increment <= 255)
          led_brightness += increment;
        else {
          ws2812_set_buffer_data_all(0, 0, 0);
          ws2812_update();
          wk_delay_ms(100);
        }
        break;

      case MODE_COLOR_TEMP:
        if (led_warmness + increment >= 0 && led_warmness + increment <= 63)
          led_warmness += increment;
        else {
          ws2812_set_buffer_data_all(0, 0, 0);
          ws2812_update();
          wk_delay_ms(100);
        }
        break;

      default:
        break;
    }

    ws2812_set_buffer_data_all(
      ceil(cct_lut[led_warmness].R * led_brightness / 255.f),
      ceil(cct_lut[led_warmness].G * led_brightness / 255.f),
      ceil(cct_lut[led_warmness].B * led_brightness / 255.f)
    );
    ws2812_update();

    /* add user code end 3 */
  }
}

  /* add user code begin 4 */

int _write(const int file, char *ptr, int len) {
  (void) file;
  size_t nChars = 0;

  if (ptr == 0)
    return 0;

  for (/* Empty */; len != 0; --len) {
    while (usart_flag_get(USART2, USART_TDBE_FLAG) == RESET);
    usart_data_transmit(USART2, *ptr++);
    if (*ptr < 0)
      return 1;
    ++nChars;
  }

  return nChars;
}

/* add user code end 4 */
