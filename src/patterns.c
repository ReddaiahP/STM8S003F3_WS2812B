#include "led.h"
#include "patterns.h"

static void color_wheel(uint8_t position, uint8_t *red, uint8_t *green, uint8_t *blue)
{
    uint16_t step;

    if (position < 85) {
        step = (uint16_t)position * 3;
        *red = (uint8_t)((255U - step) >> 3);
        *green = 0;
        *blue = (uint8_t)(step >> 3);
    } else if (position < 170) {
        position -= 85;
        step = (uint16_t)position * 3;
        *red = 0;
        *green = (uint8_t)(step >> 3);
        *blue = (uint8_t)((255U - step) >> 3);
    } else {
        position -= 170;
        step = (uint16_t)position * 3;
        *red = (uint8_t)(step >> 3);
        *green = (uint8_t)((255U - step) >> 3);
        *blue = 0;
    }
}

static uint16_t random_next(uint16_t value)
{
    return (value & 1) ? (value >> 1) ^ 0xB400 : value >> 1;
}

static void set_wheel_pixel(uint8_t index, uint8_t hue, uint8_t brightness)
{
    uint8_t red, green, blue;
    color_wheel(hue, &red, &green, &blue);
    led_set_pixel(index,
                  (uint8_t)(((uint16_t)red * brightness) >> 5),
                  (uint8_t)(((uint16_t)green * brightness) >> 5),
                  (uint8_t)(((uint16_t)blue * brightness) >> 5));
}

static void set_wheel_xy(uint8_t x, uint8_t y, uint8_t hue, uint8_t brightness)
{
    uint8_t red, green, blue;
    color_wheel(hue, &red, &green, &blue);
    led_set_xy(x, y,
               (uint8_t)(((uint16_t)red * brightness) >> 5),
               (uint8_t)(((uint16_t)green * brightness) >> 5),
               (uint8_t)(((uint16_t)blue * brightness) >> 5));
}

void pattern_rainbow_cycle(void)
{
    uint16_t phase;
    uint8_t i;

    for (;;) {
        for (phase = 0; phase < 256; phase++) {
            for (i = 0; i < LED_COUNT; i++)
                set_wheel_pixel(i, (uint8_t)(phase + i * 16), 31);
            led_show();
            led_delay_ms(20);
        }
    }
}

void pattern_color_wipe(void)
{
    uint16_t hue;
    uint8_t i;

    for (;;) {
        for (hue = 0; hue < 256; hue += 32) {
            led_clear();
            for (i = 0; i < LED_COUNT; i++) {
                set_wheel_pixel(i, (uint8_t)hue, 31);
                led_show();
                led_delay_ms(80);
            }
            led_delay_ms(250);
        }
    }
}

void pattern_comet(void)
{
    uint8_t step, trail, head;

    for (;;) {
        for (step = 0; step < LED_COUNT * 2; step++) {
            head = step % LED_COUNT;
            led_clear();
            for (trail = 0; trail < 4; trail++) {
                uint8_t index = (head + LED_COUNT - trail) % LED_COUNT;
                set_wheel_pixel(index, (uint8_t)(step * 8), (uint8_t)(31 >> trail));
            }
            led_show();
            led_delay_ms(70);
        }
    }
}

void pattern_sparkle(void)
{
    static uint16_t random = 0xACE1;
    uint8_t i;

    for (;;) {
        led_clear();
        for (i = 0; i < 3; i++) {
            random = random_next(random);
            set_wheel_pixel((uint8_t)(random & 0x0F), (uint8_t)(random >> 8), 31);
        }
        led_show();
        led_delay_ms(80);
    }
}

void pattern_breathe(void)
{
    uint8_t brightness, pixel;

    for (;;) {
        for (brightness = 1; brightness <= 31; brightness++) {
            led_clear();
            for (pixel = 0; pixel < LED_COUNT; pixel++)
                led_set_pixel(pixel,
                              (uint8_t)(8U * brightness / 31),
                              0,
                              (uint8_t)(31U * brightness / 31));
            led_show();
            led_delay_ms(25);
        }
        for (brightness = 30; brightness > 1; brightness--) {
            led_clear();
            for (pixel = 0; pixel < LED_COUNT; pixel++)
                led_set_pixel(pixel,
                              (uint8_t)(8U * brightness / 31),
                              0,
                              (uint8_t)(31U * brightness / 31));
            led_show();
            led_delay_ms(25);
        }
    }
}

void pattern_theater_chase(void)
{
    uint8_t offset, pixel, red, green, blue;
    uint16_t hue;

    for (;;) {
        for (hue = 0; hue < 256; hue += 32) {
            color_wheel((uint8_t)hue, &red, &green, &blue);
            for (offset = 0; offset < 3; offset++) {
                led_clear();
                for (pixel = offset; pixel < LED_COUNT; pixel += 3)
                    led_set_pixel(pixel, red, green, blue);
                led_show();
                led_delay_ms(120);
            }
        }
    }
}

void pattern_scanner(void)
{
    uint8_t step, head, trail;

    for (;;) {
        for (step = 0; step < (LED_COUNT * 2) - 2; step++) {
            head = (step < LED_COUNT) ? step : (LED_COUNT * 2) - 2 - step;
            led_clear();
            for (trail = 0; trail < 4; trail++) {
                if (head >= trail)
                    set_wheel_pixel((uint8_t)(head - trail), 160, (uint8_t)(31 >> trail));
            }
            led_show();
            led_delay_ms(60);
        }
    }
}

void pattern_matrix_wave(void)
{
    uint16_t phase;
    uint8_t x, y;

    for (;;) {
        for (phase = 0; phase < 256; phase += 4) {
            for (y = 0; y < MATRIX_HEIGHT; y++) {
                for (x = 0; x < MATRIX_WIDTH; x++)
                    set_wheel_xy(x, y, (uint8_t)(phase + x * 40 + y * 24), 31);
            }
            led_show();
            led_delay_ms(35);
        }
    }
}

void pattern_checkerboard(void)
{
    uint16_t phase;
    uint8_t x, y, red1, green1, blue1, red2, green2, blue2;

    for (;;) {
        for (phase = 0; phase < 256; phase += 8) {
            color_wheel((uint8_t)phase, &red1, &green1, &blue1);
            color_wheel((uint8_t)(phase + 128), &red2, &green2, &blue2);
            for (y = 0; y < MATRIX_HEIGHT; y++) {
                for (x = 0; x < MATRIX_WIDTH; x++) {
                    if ((x + y) & 1)
                        led_set_xy(x, y, red1, green1, blue1);
                    else
                        led_set_xy(x, y, red2, green2, blue2);
                }
            }
            led_show();
            led_delay_ms(100);
        }
    }
}

void pattern_fire(void)
{
    static uint16_t random = 0x5A3D;
    uint8_t pixel, red;

    for (;;) {
        for (pixel = 0; pixel < LED_COUNT; pixel++) {
            random = random_next(random);
            red = (uint8_t)(8 + (random & 0x17));
            led_set_pixel(pixel, red, red >> 2, 0);
        }
        led_show();
        led_delay_ms(60);
    }
}

void pattern_twinkle(void)
{
    static uint16_t random = 0xBEEF;
    static uint8_t levels[LED_COUNT];
    static uint8_t hues[LED_COUNT];
    uint8_t i, red, green, blue;

    for (;;) {
        for (i = 0; i < LED_COUNT; i++)
            if (levels[i])
                levels[i]--;

        for (i = 0; i < 2; i++) {
            random = random_next(random);
            levels[random & 0x0F] = 31;
            hues[random & 0x0F] = (uint8_t)(random >> 8);
        }

        for (i = 0; i < LED_COUNT; i++) {
            color_wheel(hues[i], &red, &green, &blue);
            led_set_pixel(i,
                          (uint8_t)(((uint16_t)red * levels[i]) >> 5),
                          (uint8_t)(((uint16_t)green * levels[i]) >> 5),
                          (uint8_t)(((uint16_t)blue * levels[i]) >> 5));
        }
        led_show();
        led_delay_ms(60);
    }
}

void pattern_matrix_rain(void)
{
    static uint8_t heads[MATRIX_WIDTH] = {0, 2, 1, 3};
    uint8_t x, trail, head;

    for (;;) {
        led_clear();
        for (x = 0; x < MATRIX_WIDTH; x++) {
            head = heads[x];
            for (trail = 0; trail < 3; trail++) {
                if (head >= trail && head - trail < MATRIX_HEIGHT)
                    led_set_xy(x, (uint8_t)(head - trail), 0,
                               (uint8_t)(31 >> trail), 0);
            }
            heads[x]++;
            if (heads[x] >= MATRIX_HEIGHT + 3)
                heads[x] = 0;
        }
        led_show();
        led_delay_ms(140);
    }
}

void pattern_solid_colors(void)
{
    static const uint8_t colors[4][3] = {
        {31, 0, 0}, {0, 31, 0}, {0, 0, 31}, {31, 31, 31}
    };
    uint8_t color, pixel;

    for (;;) {
        for (color = 0; color < 4; color++) {
            for (pixel = 0; pixel < LED_COUNT; pixel++)
                led_set_pixel(pixel, colors[color][0], colors[color][1], colors[color][2]);
            led_show();
            led_delay_ms(500);
        }
    }
}
