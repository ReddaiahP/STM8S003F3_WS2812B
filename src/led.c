#include "stm8s.h"
#include "led.h"

#define SERPENTINE  1
#define SPI_TXE     0x02
#define SPI_BSY     0x80

static uint8_t frame[LED_COUNT * 3];
static uint8_t encoded[LED_COUNT * 3 * 5];

void led_delay_ms(uint16_t ms)
{
    volatile uint16_t i;
    while (ms--)
        for (i = 0; i < 1000; i++);
}

static void spi_init(void)
{
    GPIOC->ODR &= ~((1 << 6) | (1 << 5));
    GPIOC->DDR |= (1 << 6) | (1 << 5);
    GPIOC->CR1 |= (1 << 6) | (1 << 5);
    GPIOC->CR2 |= (1 << 6);

    SPI->CR2 = 0x03;
    SPI->CR1 = 0x0C;
    SPI->CR1 |= 0x40;
}

static void encode_frame(void)
{
    uint8_t i, j, out = 0;
    uint8_t value;
    uint8_t bit_count = 0;
    uint16_t bits = 0;

    for (i = 0; i < sizeof(frame); i++) {
        value = frame[i];
        for (j = 0; j < 8; j++) {
            bits = (bits << 5) | ((value & 0x80) ? 0x1C : 0x10);
            value <<= 1;
            bit_count += 5;
            if (bit_count >= 8) {
                bit_count -= 8;
                encoded[out++] = (uint8_t)(bits >> bit_count);
                bits &= (uint16_t)((1U << bit_count) - 1U);
            }
        }
    }
}

void led_show(void)
{
    uint8_t i;
    volatile uint16_t d;

    encode_frame();
    for (i = 0; i < sizeof(encoded); i++) {
        while (!(SPI->SR & SPI_TXE));
        SPI->DR = encoded[i];
    }

    while (SPI->SR & SPI_BSY);
    for (d = 0; d < 1000; d++);
}

void led_set_pixel(uint8_t index, uint8_t red, uint8_t green, uint8_t blue)
{
    uint8_t offset = index * 3;
    frame[offset] = green;
    frame[offset + 1] = red;
    frame[offset + 2] = blue;
}

void led_set_xy(uint8_t x, uint8_t y, uint8_t red, uint8_t green, uint8_t blue)
{
    uint8_t column = x;
#if SERPENTINE
    if (y & 1)
        column = (MATRIX_WIDTH - 1) - x;
#endif
    led_set_pixel(y * MATRIX_WIDTH + column, red, green, blue);
}

void led_clear(void)
{
    uint8_t i;
    for (i = 0; i < sizeof(frame); i++)
        frame[i] = 0;
}

void led_init(void)
{
    CLK->CKDIVR = 0x00;
    spi_init();
    led_delay_ms(100);
    led_clear();
    led_show();
    led_delay_ms(100);
    led_show();
    led_delay_ms(200);
}
