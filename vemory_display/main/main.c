/*
 * Vemory - Demo da parte do display (Leticia)
 *
 * Mostra em loop: boas-vindas -> foto + pergunta (2x) -> acerto -> incentivo.
 * Esse arquivo e SO para testar a minha parte. No projeto final, quem chama
 * as telas e a maquina de estados da Naiemili, e o Ryan monta o SPIFFS.
 */
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "display.h"
#include "telas.h"

#define TESTE_CORES_NO_INICIO 1   /* 1 = mostra barras R/G/B/branco/preto na 1a ligacao */

#define ESPERA(ms) vTaskDelay(pdMS_TO_TICKS(ms))

void app_main(void)
{
    ESP_ERROR_CHECK(display_init());

#if TESTE_CORES_NO_INICIO
    /* Esperado, de cima p/ baixo: vermelho, verde, azul, branco, preto. */
    display_teste_cores();
    ESPERA(3000);
#endif

    while (1) {
        tela_boas_vindas();
        ESPERA(3000);

        /* Sem SPIFFS montado, aparece o quadro cinza "Sem foto" (esperado no teste). */
        tela_foto_opcoes("/spiffs/foto_01.rgb565", "Maria", "Quem é a sua neta mais nova?");
        ESPERA(3000);

        tela_foto_opcoes("/spiffs/foto_02.rgb565", "Tio Fernando", "Quem mora em Recife?");
        ESPERA(3000);

        tela_confirmacao(true);
        ESPERA(3000);

        tela_confirmacao(false);
        ESPERA(3000);
    }
}
