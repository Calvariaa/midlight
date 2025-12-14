//
// Created by Calvaria on 2025/9/20.
//

#include "../inc/encoder.h"
#include <math.h>

// 归一化弧度
double normalize_rad(const float _theta) {
  const double a = fmod(_theta, M_PI * 2);
  return a >= 0 ? a : (a + M_PI * 2);
}

uint16_t read_encoder(void) {
  // while(spi_i2s_flag_get(SPI1, SPI_I2S_TDBE_FLAG) == RESET);
  // spi_i2s_data_transmit(SPI1, 0xFFFF);
  // while(spi_i2s_flag_get(SPI1, SPI_I2S_RDBF_FLAG) == RESET);
  uint16_t u16Data = spi_i2s_data_receive(SPI1);
  // return (u16Data & 0x7fff) >> 1;
  return u16Data;
}