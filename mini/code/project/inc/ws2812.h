//
// Created by Calvaria on 2025/12/12.
//

#ifndef AT32L021F8P7_WORKBENCH_WS2812_H
#define AT32L021F8P7_WORKBENCH_WS2812_H

#include <stdint.h>

//            编码 0 : 11000000
#define CODE_0		0xC0
//            编码 1 : 11111000
#define CODE_1		0xF8
/*ws2812b灯珠数量*/
#define WS2812B_AMOUNT		4

typedef struct
{
  uint8_t R;
  uint8_t G;
  uint8_t B;
} tWs2812bCache_TypeDef;

extern tWs2812bCache_TypeDef g_ws2812_buffer_data[WS2812B_AMOUNT];

void ws2812_move_front(void);
void ws2812_set_buffer_data_all(uint8_t r, uint8_t g, uint8_t b);
void ws2812_set_buffer_spi(uint16_t Ws2b812b_NUM, uint8_t r,uint8_t g,uint8_t b);
void ws2812_update(void);


#endif //AT32L021F8P7_WORKBENCH_WS2812_H