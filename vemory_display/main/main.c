/*
 * Vemory - Demo da parte do display (Leticia)
 *
 * Mostra em loop: boas-vindas -> foto + pergunta (2x) -> acerto -> incentivo.
 * Esse arquivo e SO para testar a minha parte. No projeto final, quem chama
 * as telas e a maquina de estados da Naiemili, e o Ryan monta o SPIFFS.
 *
 * Integracao:
 * - Leticia: inicializacao e exibicao do display.
 * - Naiemili: logica do jogo, botoes, perguntas e verificacao das respostas.
 * - Ryan: montagem do SPIFFS e arquivos das fotos.
 */

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <stddef.h>

#include "display.h"
#include "telas.h"
#include "naiemili_jogo.h"

#define TESTE_CORES_NO_INICIO 1
/* 1 = mostra barras R/G/B/branco/preto na 1a ligacao */

#define ESPERA(ms) vTaskDelay(pdMS_TO_TICKS(ms))

void app_main(void)
{
    /*
     * INICIALIZACAO DO DISPLAY - LETICIA
     */
    ESP_ERROR_CHECK(display_init());

#if TESTE_CORES_NO_INICIO
    /* Esperado, de cima p/ baixo: vermelho, verde, azul, branco, preto. */
    display_teste_cores();
    ESPERA(3000);
#endif

    /*
     * CADASTRO DAS OPCOES - NAIEMILI
     */

    /* Opcoes da primeira pergunta */
    static const NaiemiliOpcao opcoes_pergunta1[] = {
        {
            "/spiffs/foto_01.rgb565",
            "Maria",
            "Quem é a sua neta mais nova?",
            true
        },
        {
            "/spiffs/foto_02.rgb565",
            "Tio Fernando",
            "Quem é a sua neta mais nova?",
            false
        }
    };

    /* Opcoes da segunda pergunta */
    static const NaiemiliOpcao opcoes_pergunta2[] = {
        {
            "/spiffs/foto_01.rgb565",
            "Maria",
            "Quem mora em Recife?",
            false
        },
        {
            "/spiffs/foto_02.rgb565",
            "Tio Fernando",
            "Quem mora em Recife?",
            true
        }
    };

    /*
     * ORGANIZACAO DAS QUESTOES - NAIEMILI
     */

    static const NaiemiliQuestao questoes[] = {
        {
            opcoes_pergunta1,
            sizeof(opcoes_pergunta1) / sizeof(opcoes_pergunta1[0])
        },
        {
            opcoes_pergunta2,
            sizeof(opcoes_pergunta2) / sizeof(opcoes_pergunta2[0])
        }
    };

    /*
     * INICIO DA LOGICA DO JOGO - NAIEMILI
     *
     * A logica controla:
     * - Apresentacao das perguntas;
     * - Navegacao entre familiares;
     * - Leitura dos botoes;
     * - Selecao das respostas;
     * - Verificacao de acertos e erros;
     * - Contagem de pontos;
     * - Avanco entre as questoes.
     *
     * A exibicao das telas continua sendo feita pelas funcoes da Leticia.
     */

    naiemili_jogo_iniciar(
        questoes,
        sizeof(questoes) / sizeof(questoes[0])
    );
}
