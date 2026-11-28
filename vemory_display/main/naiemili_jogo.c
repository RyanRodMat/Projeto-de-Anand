#include "naiemili_jogo.h"
#include "telas.h"

#include <stdbool.h>
#include <stddef.h>

#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

/* ---------------- CONFIGURACAO ---------------- */

#define BOTAO_PROXIMO     GPIO_NUM_25
#define BOTAO_SELECIONAR  GPIO_NUM_26

#define TEMPO_DEBOUNCE_MS 200
#define TEMPO_FEEDBACK_MS 1200

static const char *TAG = "NAIEMILI_JOGO";

/* ---------------- BOTOES ---------------- */

/*
 * Configura os botoes com resistor pull-up interno.
 * Os botoes devem ligar o GPIO ao GND quando pressionados.
 */
static esp_err_t configurar_botoes(void)
{
    gpio_config_t config = {
        .pin_bit_mask = (1ULL << BOTAO_PROXIMO) |
                        (1ULL << BOTAO_SELECIONAR),

        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    return gpio_config(&config);
}

/*
 * Espera o usuario soltar os botoes.
 */
static void aguardar_soltar_botoes(void)
{
    while (gpio_get_level(BOTAO_PROXIMO) == 0 ||
           gpio_get_level(BOTAO_SELECIONAR) == 0) {

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

/*
 * Aguarda uma nova pressionada.
 *
 * Retorna:
 * 1 = proximo
 * 2 = selecionar
 */
static int aguardar_botao(void)
{
    while (1) {

        if (gpio_get_level(BOTAO_PROXIMO) == 0) {

            vTaskDelay(pdMS_TO_TICKS(TEMPO_DEBOUNCE_MS));

            if (gpio_get_level(BOTAO_PROXIMO) == 0) {
                aguardar_soltar_botoes();
                return 1;
            }
        }

        if (gpio_get_level(BOTAO_SELECIONAR) == 0) {

            vTaskDelay(pdMS_TO_TICKS(TEMPO_DEBOUNCE_MS));

            if (gpio_get_level(BOTAO_SELECIONAR) == 0) {
                aguardar_soltar_botoes();
                return 2;
            }
        }

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

/* ---------------- EXIBICAO ---------------- */

/*
 * Mostra a foto, o nome e a pergunta da opcao atual.
 */
static void mostrar_opcao(
    const NaiemiliQuestao *questao,
    size_t indice
)
{
    const NaiemiliOpcao *opcao = &questao->opcoes[indice];

    tela_foto_opcoes(
        opcao->caminho_foto,
        opcao->nome,
        opcao->pergunta
    );
}

/* ---------------- LOGICA DO JOGO ---------------- */

void naiemili_jogo_iniciar(
    const NaiemiliQuestao *questoes,
    size_t quantidade_questoes
)
{
    /* Verifica se existem questoes cadastradas */
    if (questoes == NULL || quantidade_questoes == 0) {

        ESP_LOGE(TAG, "Nenhuma questao cadastrada.");
        return;
    }

    /* Verifica se os botoes foram configurados */
    esp_err_t erro = configurar_botoes();

    if (erro != ESP_OK) {

        ESP_LOGE(TAG, "Erro ao configurar os botoes: %s",
                 esp_err_to_name(erro));

        return;
    }

    size_t pontuacao = 0;

    /* Mostra a tela inicial */
    tela_boas_vindas();

    ESP_LOGI(TAG, "Jogo iniciado.");

    /* Espera o usuario apertar um botao */
    aguardar_botao();

    /* Percorre todas as questoes */
    for (size_t i = 0; i < quantidade_questoes; i++) {

        const NaiemiliQuestao *questao = &questoes[i];

        /* Verifica se a questao possui opcoes */
        if (questao->opcoes == NULL ||
            questao->quantidade_opcoes == 0) {

            ESP_LOGW(TAG, "Questao %u sem opcoes.",
                     (unsigned int)i);

            continue;
        }

        size_t opcao_atual = 0;

        bool acertou = false;

        /* Mostra a primeira opcao */
        mostrar_opcao(questao, opcao_atual);

        /*
         * Continua ate o usuario encontrar
         * a resposta correta.
         */
        while (!acertou) {

            int botao = aguardar_botao();

            /* BOTAO 1: PASSAR PARA A PROXIMA FOTO */
            if (botao == 1) {

                opcao_atual++;

                /* Volta para a primeira opcao */
                if (opcao_atual >= questao->quantidade_opcoes) {
                    opcao_atual = 0;
                }

                mostrar_opcao(questao, opcao_atual);

                ESP_LOGI(TAG, "Opcao selecionada: %u",
                         (unsigned int)opcao_atual);
            }

            /* BOTAO 2: CONFIRMAR RESPOSTA */
            else if (botao == 2) {

                acertou =
                    questao->opcoes[opcao_atual].resposta_correta;

                /* Mostra o resultado */
                tela_confirmacao(acertou);

                vTaskDelay(
                    pdMS_TO_TICKS(TEMPO_FEEDBACK_MS)
                );

                if (acertou) {

                    pontuacao++;

                    ESP_LOGI(TAG, "Resposta correta!");

                } else {

                    ESP_LOGI(TAG, "Resposta incorreta. Tente novamente.");

                    /* Volta a mostrar a opcao atual */
                    mostrar_opcao(questao, opcao_atual);
                }
            }
        }

        ESP_LOGI(TAG, "Questao %u finalizada.",
                 (unsigned int)(i + 1));
    }

    /* Finalizacao */
    ESP_LOGI(TAG, "Todas as questoes foram respondidas.");

    ESP_LOGI(TAG, "Pontuacao final: %u de %u",
             (unsigned int)pontuacao,
             (unsigned int)quantidade_questoes);
}
