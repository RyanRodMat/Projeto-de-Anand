#include "naiemili_jogo.h"
#include "telas.h"

#include <stdbool.h>
#include <stddef.h>

#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

#define BOTAO_PROXIMO GPIO_NUM_25
#define BOTAO_SELECIONAR GPIO_NUM_26

#define TEMPO_DEBOUNCE_MS 200
#define TEMPO_FEEDBACK_MS 1200

static const char *TAG = "NAIEMILI_JOGO";

/* Configura os dois botoes */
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

/* Espera os botoes serem soltos */
static void aguardar_soltar_botoes(void)
{
    while (gpio_get_level(BOTAO_PROXIMO) == 0 ||
           gpio_get_level(BOTAO_SELECIONAR) == 0) {
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

/* Mostra a opcao selecionada */
static void mostrar_opcao(const NaiemiliQuestao *questao,
                          size_t indice)
{
    const NaiemiliOpcao *opcao = &questao->opcoes[indice];

    tela_foto_opcoes(
        opcao->caminho_foto,
        opcao->nome,
        opcao->pergunta
    );
}

/* Funcao principal do jogo */
void naiemili_jogo_iniciar(
    const NaiemiliQuestao *questoes,
    size_t quantidade_questoes
)
{
    if (questoes == NULL || quantidade_questoes == 0) {
        ESP_LOGE(TAG, "Nenhuma questao cadastrada.");
        return;
    }

    if (configurar_botoes() != ESP_OK) {
        ESP_LOGE(TAG, "Erro ao configurar os botoes.");
        return;
    }

    size_t pontuacao = 0;

    /* Tela inicial */
    tela_boas_vindas();

    /* Espera o primeiro botao ser pressionado */
    while (gpio_get_level(BOTAO_PROXIMO) == 1 &&
           gpio_get_level(BOTAO_SELECIONAR) == 1) {
        vTaskDelay(pdMS_TO_TICKS(20));
    }

    vTaskDelay(pdMS_TO_TICKS(TEMPO_DEBOUNCE_MS));
    aguardar_soltar_botoes();

    /* Percorre as questoes */
    size_t indice_questao = 0;

    while (indice_questao < quantidade_questoes) {

        const NaiemiliQuestao *questao =
            &questoes[indice_questao];

        if (questao->opcoes == NULL ||
            questao->quantidade_opcoes == 0) {
            indice_questao++;
            continue;
        }

        size_t opcao_atual = 0;

        mostrar_opcao(questao, opcao_atual);

        bool resposta_confirmada = false;

        while (!resposta_confirmada) {

            /* Botao proximo */
            if (gpio_get_level(BOTAO_PROXIMO) == 0) {

                vTaskDelay(pdMS_TO_TICKS(TEMPO_DEBOUNCE_MS));

                if (gpio_get_level(BOTAO_PROXIMO) == 0) {

                    opcao_atual++;

                    if (opcao_atual >= questao->quantidade_opcoes) {
                        opcao_atual = 0;
                    }

                    mostrar_opcao(questao, opcao_atual);
                    aguardar_soltar_botoes();
                }
            }

            /* Botao selecionar */
            else if (gpio_get_level(BOTAO_SELECIONAR) == 0) {

                vTaskDelay(pdMS_TO_TICKS(TEMPO_DEBOUNCE_MS));

                if (gpio_get_level(BOTAO_SELECIONAR) == 0) {

                    bool acertou =
                        questao->opcoes[opcao_atual].resposta_correta;

                    tela_confirmacao(acertou);

                    vTaskDelay(pdMS_TO_TICKS(TEMPO_FEEDBACK_MS));

                    if (acertou) {
                        pontuacao++;
                        resposta_confirmada = true;
                    } else {
                        /* Permite tentar novamente */
                        mostrar_opcao(questao, opcao_atual);
                    }

                    aguardar_soltar_botoes();
                }
            }

            vTaskDelay(pdMS_TO_TICKS(20));
        }

        if (resposta_confirmada) {
            indice_questao++;
        }
    }

    ESP_LOGI(TAG, "Jogo finalizado. Pontuacao: %u",
             (unsigned int)pontuacao);
}

