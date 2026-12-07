#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"

#include "botoes.h"
#include "config.h"
#include "dados.h"
#include "display.h"
#include "jogo.h"
#include "leds.h"
#include "sdcard.h"
#include "som.h"
#include "telas.h"
#include "toque.h"
#include "web.h"

void app_main(void)
{
    esp_err_t r = nvs_flash_init();
    if (r == ESP_ERR_NVS_NO_FREE_PAGES || r == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ESP_ERROR_CHECK(nvs_flash_init());
    }

    ESP_ERROR_CHECK(display_init());
    leds_init();
    som_init();
    botoes_init();
    ESP_ERROR_CHECK(toque_init());

#if TESTE_NO_BOOT
    display_teste_cores();
    led_verde();
    vTaskDelay(pdMS_TO_TICKS(1000));
    led_amarelo();
    vTaskDelay(pdMS_TO_TICKS(1000));
    leds_apagar();
#endif

    if (sd_init() != ESP_OK) {
        tela_erro("Cartao SD nao encontrado");
        return;
    }

    dados_init();
    ESP_ERROR_CHECK(web_iniciar());

    xTaskCreate(jogo_tarefa, "jogo", 8192, NULL, 5, NULL);
}
