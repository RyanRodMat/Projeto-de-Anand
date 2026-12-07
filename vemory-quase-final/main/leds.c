#include "leds.h"

#include "driver/gpio.h"
#include "config.h"

static void set_rgb(int r, int g)
{
#if LED_ANODO_COMUM
    r = !r;
    g = !g;
#endif
    gpio_set_level(PIN_LED_R, r);
    gpio_set_level(PIN_LED_G, g);
}

void leds_init(void)
{
    gpio_config_t io = {
        .pin_bit_mask = (1ULL << PIN_LED_R) | (1ULL << PIN_LED_G),
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_config(&io);
    leds_apagar();
}

void led_verde(void)   { set_rgb(0, 1); }
void led_amarelo(void) { set_rgb(1, 1); }
void leds_apagar(void) { set_rgb(0, 0); }
