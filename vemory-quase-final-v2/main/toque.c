#include "toque.h"

#include <stdbool.h>
#include "config.h"
#include "driver/gpio.h"
#include "esp_adc/adc_oneshot.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#if TOQUE_HABILITADO
static adc_oneshot_unit_handle_t s_adc;

static adc_channel_t gpio_para_adc1(int gpio, bool *ok)
{
    *ok = true;
    switch (gpio) {
        case 32: return ADC_CHANNEL_4;
        case 33: return ADC_CHANNEL_5;
        case 34: return ADC_CHANNEL_6;
        case 35: return ADC_CHANNEL_7;
        case 36: return ADC_CHANNEL_0;
        case 39: return ADC_CHANNEL_3;
        default: *ok = false; return ADC_CHANNEL_0;
    }
}

static int ler_eixo(int pin_pos, int pin_neg, int pin_leitura, adc_channel_t ch, bool ok)
{
    gpio_set_direction(pin_pos, GPIO_MODE_OUTPUT);
    gpio_set_direction(pin_neg, GPIO_MODE_OUTPUT);
    gpio_set_level(pin_pos, 1);
    gpio_set_level(pin_neg, 0);

    gpio_set_direction(pin_leitura, GPIO_MODE_INPUT);
    gpio_set_pull_mode(pin_leitura, GPIO_FLOATING);

    vTaskDelay(pdMS_TO_TICKS(2));
    if (ok && s_adc) {
        int raw = 0;
        if (adc_oneshot_read(s_adc, ch, &raw) == ESP_OK) return raw;
    }
    return 0;
}

static void tarefa_toque(void *arg)
{
    (void)arg;
    bool ok = false;
    adc_channel_t ch_yp = gpio_para_adc1(TOQUE_YP, &ok);
    for (;;) {
        int val = ler_eixo(TOQUE_XP, TOQUE_XM, TOQUE_YP, ch_yp, ok);
        (void)val;
        vTaskDelay(pdMS_TO_TICKS(40));
    }
}

esp_err_t toque_init(void)
{
    bool ok = false;
    adc_channel_t ch_yp = gpio_para_adc1(TOQUE_YP, &ok);
    if (ok) {
        adc_oneshot_unit_init_cfg_t cfg = { .unit_id = ADC_UNIT_1 };
        if (adc_oneshot_new_unit(&cfg, &s_adc) == ESP_OK) {
            adc_oneshot_chan_cfg_t ch_cfg = {
                .bitwidth = ADC_BITWIDTH_12,
                .atten = ADC_ATTEN_DB_12,
            };
            adc_oneshot_config_channel(s_adc, ch_yp, &ch_cfg);
        }
    }
    xTaskCreate(tarefa_toque, "toque", 2560, NULL, 3, NULL);
    return ESP_OK;
}
#else
esp_err_t toque_init(void)
{
    return ESP_OK;
}
#endif
