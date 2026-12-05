#ifndef LED_H
#define LED_H

#include <stdint.h>

#define LED_COUNT       16
#define MATRIX_WIDTH    4
#define MATRIX_HEIGHT   4

void led_init(void);
void led_set_pixel(uint8_t index, uint8_t red, uint8_t green, uint8_t blue);
void led_set_xy(uint8_t x, uint8_t y, uint8_t red, uint8_t green, uint8_t blue);
void led_clear(void);
void led_show(void);
void led_delay_ms(uint16_t ms);

#endif
