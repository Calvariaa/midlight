//
// Created by Calvaria on 2025/12/12.
//

#include "ws2812.h"
#include "wk_system.h"


//灯条显存SPI数据缓存
uint8_t g_ws2812_buffer_spi[WS2812B_AMOUNT * 24] = {0};

//灯条显存
tWs2812bCache_TypeDef g_ws2812_buffer_data[WS2812B_AMOUNT] = {
  //R    G      B
  {0XFF, 0X00, 0X00},
  {0X00, 0XFF, 0X00},
  {0X00, 0X00, 0XFF},
  {0XFF, 0XFF, 0XFF},
};

void ws2812_move_front(void)
{
  uint8_t i;
  uint8_t temp[3];
  temp[0] = g_ws2812_buffer_data[0].R;
  temp[1] = g_ws2812_buffer_data[0].G;
  temp[2] = g_ws2812_buffer_data[0].B;
  for (i = 0; i < WS2812B_AMOUNT-1; i++)
  {
    g_ws2812_buffer_data[i].R = g_ws2812_buffer_data[i+1].R;
    g_ws2812_buffer_data[i].G = g_ws2812_buffer_data[i+1].G;
    g_ws2812_buffer_data[i].B = g_ws2812_buffer_data[i+1].B;
  }
  g_ws2812_buffer_data[3].R = temp[0];
  g_ws2812_buffer_data[3].G = temp[1];
  g_ws2812_buffer_data[3].B = temp[2];
}

void ws2812_set_buffer_data_all(uint8_t r, uint8_t g, uint8_t b) {
  for (uint8_t iLED = 0; iLED < WS2812B_AMOUNT; iLED++) {
    g_ws2812_buffer_data[iLED].R = r;
    g_ws2812_buffer_data[iLED].G = g;
    g_ws2812_buffer_data[iLED].B = b;
  }

}

void ws2812_set_buffer_spi(uint16_t led_num, uint8_t r, uint8_t g, uint8_t b) {
  uint8_t *pR = &g_ws2812_buffer_spi[(led_num) * 24 + 8];
  uint8_t *pG = &g_ws2812_buffer_spi[(led_num) * 24];
  uint8_t *pB = &g_ws2812_buffer_spi[(led_num) * 24 + 16];

  for (uint8_t i = 0; i < 8; i++) {
    if (g & 0x80) {
      *pG = CODE_1;
    } else {
      *pG = CODE_0;
    }
    if (r & 0x80) {
      *pR = CODE_1;
    } else {
      *pR = CODE_0;
    }
    if (b & 0x80) {
      *pB = CODE_1;
    } else {
      *pB = CODE_0;
    }
    r <<= 1;
    g <<= 1;
    b <<= 1;
    pR++;
    pG++;
    pB++;
  }
}

void ws2812_update(void) {
  uint8_t dat = 0;

  // 将g_ws2812_buffer_data数据解析成g_ws2812_buffer_spi数据
  for (uint8_t iLED = 0; iLED < WS2812B_AMOUNT; iLED++) {
    ws2812_set_buffer_spi(iLED, g_ws2812_buffer_data[iLED].R, g_ws2812_buffer_data[iLED].G, g_ws2812_buffer_data[iLED].B);
  }

  // AT32 SPI总线输出数据
  spi_i2s_data_transmit(SPI1, g_ws2812_buffer_spi[0]); // 发送第一个字节
  for (uint16_t i = 1; i < sizeof(g_ws2812_buffer_spi); i++) {
    while (spi_i2s_flag_get(SPI1, SPI_I2S_TDBE_FLAG) == RESET); // 等待发送缓冲区空
    spi_i2s_data_transmit(SPI1, g_ws2812_buffer_spi[i]);
  }

  // 等待最后一个字节发送完成
  while (spi_i2s_flag_get(SPI1, SPI_I2S_BF_FLAG) == SET); // 等待总线空闲

  // 使总线输出低电平（发送一个0）
  spi_i2s_data_transmit(SPI1, dat);
  while (spi_i2s_flag_get(SPI1, SPI_I2S_BF_FLAG) == SET); // 等待发送完成

  //帧信号：一个大于50us的低电平
  wk_delay_us(50);
}
