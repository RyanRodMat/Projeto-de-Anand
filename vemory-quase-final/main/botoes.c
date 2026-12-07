#include "botoes.h"

#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "config.h"

void botoes_init(void)
{
    gpio_config_t io = {
        .pin_bit_mask = (1ULL << PIN_BTN_CONFIRMA),
        .mode = GPIO_MODE_INPUT,
    };
    gpio_config(&io);
}

bool botao_confirmar_pressionado(void)
{
    if (gpio_get_level(PIN_BTN_CONFIRMA) == 0) {
        vTaskDelay(pdMS_TO_TICKS(30)); /* debounce */
        return gpio_get_level(PIN_BTN_CONFIRMA) == 0;
    }
    return false;
}

void botao_esperar_clique(void)
{
    while (!botao_confirmar_pressionado()) {
        vTaskDelay(pdMS_TO_TICKS(20));
    }
    while (gpio_get_level(PIN_BTN_CONFIRMA) == 0) {
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
