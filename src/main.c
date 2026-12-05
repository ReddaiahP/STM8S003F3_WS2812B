#include "stm8s.h"

#define NUM_LEDS     16
#define MATRIX_W     4
#define MATRIX_H     4
#define SERPENTINE   1      // 1 = odd rows run right-to-left
#define TEST_MODE    0      // 1 = light one LED at a time, 0 = row scan demo

#define SPI_TXE      0x02
#define SPI_BSY      0x80

static uint8_t frame[NUM_LEDS * 3];      // WS2812 order: G, R, B
static uint8_t encoded[sizeof(frame) * 5];

static void delay_ms(uint16_t ms)        // rough, not calibrated
{
    volatile uint16_t i;
    while (ms--)
        for (i = 0; i < 1000; i++);
}

static void spi_init(void)
{
    // Hold the data line low as a plain GPIO first, so it never floats
    GPIOC->ODR &= ~((1 << 6) | (1 << 5));
    GPIOC->DDR |= (1 << 6) | (1 << 5);   // PC6 = MOSI, PC5 = SCK
    GPIOC->CR1 |= (1 << 6) | (1 << 5);   // push-pull
    GPIOC->CR2 |= (1 << 6);              // fast edges on MOSI

    SPI->CR2 = 0x03;                     // SSM = 1, SSI = 1
    SPI->CR1 = 0x0C;                     // master, fmaster/4 (4 MHz), MSB first, mode 0
    SPI->CR1 |= 0x40;                    // SPE: enable SPI
}

static void ws_encode_frame(void)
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

static void ws_show(void)
{
    uint8_t i;
    volatile uint16_t d;

    ws_encode_frame();
    for (i = 0; i < sizeof(encoded); i++) {
        while (!(SPI->SR & SPI_TXE));
        SPI->DR = encoded[i];
    }

    while (SPI->SR & SPI_BSY);           // wait for the last byte to leave
    for (d = 0; d < 1000; d++);          // latch: line low for more than 50 us
}

static void set_pixel(uint8_t n, uint8_t r, uint8_t g, uint8_t b)
{
    uint8_t k = n * 3;
    frame[k]     = g;
    frame[k + 1] = r;
    frame[k + 2] = b;
}

static void set_xy(uint8_t x, uint8_t y, uint8_t r, uint8_t g, uint8_t b)
{
    uint8_t col = x;
#if SERPENTINE
    if (y & 1)
        col = (MATRIX_W - 1) - x;
#endif
    set_pixel(y * MATRIX_W + col, r, g, b);
}

static void clear_all(void)
{
    uint8_t i;
    for (i = 0; i < sizeof(frame); i++)
        frame[i] = 0;
}

/* "OFF command": all LEDs black, then latched */
static void ws_off(void)
{
    clear_all();
    ws_show();
}

void main(void)
{
    uint8_t n = 0;
    uint8_t x, y;

    CLK->CKDIVR = 0x00;                  // HSI 16 MHz, no divider

    spi_init();
    delay_ms(100);                       // let the LED supply and line settle

    ws_off();                            // 1) OFF command to all LEDs
    delay_ms(100);                       // 2) wait
    ws_off();                            //    send it again to be safe
    delay_ms(200);                       // 3) longer wait before real data

    for (;;) {                           // 4) initial data / normal operation
#if TEST_MODE
        clear_all();
        set_pixel(n, 0, 32, 0);
        ws_show();
        n = (n + 1) % NUM_LEDS;
        delay_ms(1000);
#else
        for (y = 0; y < MATRIX_H; y++) {
            for (x = 0; x < MATRIX_W; x++) {
                clear_all();
                set_xy(x, y, 32, 0, 0);
                ws_show();
                delay_ms(150);
            }
        }
#endif
    }
}