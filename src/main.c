#include "led.h"
#include "patterns.h"

void main(void)
{
    led_init();
    pattern_checkerboard();
}
