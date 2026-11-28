#include "naiemili_jogo.h"

#include <stdbool.h>
#include <stddef.h>

#include "telas.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/* ---------------- CONFIGURACAO DOS BOTOES ---------------- */

#define BOTAO_PROXIMO    GPIO_NUM_25
#define BOTAO_SELECIONAR GPIO_NUM_26

#define TEMPO_DEBOUNCE_MS 50
#define TEMPO_MENSAGEM_MS 1200

/* ---------------- CONFIGURACAO GPIO ---------------- */

static void configurar_botoes(void)
{
    gpio_config_t config = {
        .pin_bit_mask = (1ULL << BOTAO_PROXIMO) |
                        (1ULL << BOTAO_SELECIONAR),

        .mode = GPIO_MODE_INPUT,

        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,

        .intr_type = GPIO_INTR_DISABLE
    };

    gpio_config(&config);
}

/* ---------------- LEITURA DOS BOTOES ---------------- */

/*
 * Retorna:
 * 1 = botao proximo
 * 2 = botao selecionar
 */

static int aguardar_botao(void)
{
    while (1)
    {
        if (gpio_get_level(BOTAO_PROXIMO) == 0)
        {
            vTaskDelay(pdMS_TO_TICKS(TEMPO_DEBOUNCE_MS));

            if (gpio_get_level(BOTAO_PROXIMO) == 0)
            {
                while (gpio_get_level(BOTAO_PROXIMO) == 0)
                {
                    vTaskDelay(pdMS_TO_TICKS(10));
                }

                return 1;
            }
        }

        if (gpio_get_level(BOTAO_SELECIONAR) == 0)
        {
            vTaskDelay(pdMS_TO_TICKS(TEMPO_DEBOUNCE_MS));

            if (gpio_get_level(BOTAO_SELECIONAR) == 0)
            {
                while (gpio_get_level(BOTAO_SELECIONAR) == 0)
                {
                    vTaskDelay(pdMS_TO_TICKS(10));
                }

                return 2;
            }
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

/* ---------------- EXIBICAO DA OPCAO ---------------- */

static void mostrar_opcao(
    const NaiemiliOpcao *opcao)
{
    if (opcao == NULL)
    {
        return;
    }

    tela_foto_opcoes(
        opcao->caminho_foto,
        opcao->nome,
        opcao->pergunta
    );
}

/* ---------------- LOGICA DE CADA QUESTAO ---------------- */

static bool executar_questao(
    const NaiemiliQuestao *questao)
{
    if (questao == NULL ||
        questao->opcoes == NULL ||
        questao->quantidade_opcoes == 0)
    {
        return false;
    }

    size_t opcao_atual = 0;

    /* Mostra a primeira opcao */
    mostrar_opcao(&questao->opcoes[opcao_atual]);

    while (1)
    {
        int botao = aguardar_botao();

        /* Avanca para o proximo familiar */
        if (botao == 1)
        {
            opcao_atual++;

            if (opcao_atual >= questao->quantidade_opcoes)
            {
                opcao_atual = 0;
            }

            mostrar_opcao(&questao->opcoes[opcao_atual]);
        }

        /* Seleciona a opcao atual */
        else if (botao == 2)
        {
            bool acertou =
                questao->opcoes[opcao_atual].resposta_correta;

            tela_confirmacao(acertou);

            vTaskDelay(
                pdMS_TO_TICKS(TEMPO_MENSAGEM_MS)
            );

            if (acertou)
            {
                return true;
            }

            /* Se errar, continua na mesma questao */
            mostrar_opcao(&questao->opcoes[opcao_atual]);
        }
    }
}

/* ---------------- INICIO DO JOGO ---------------- */

void naiemili_jogo_iniciar(
    const NaiemiliQuestao *questoes,
    size_t quantidade_questoes
)
{
    /* Verifica se existem questoes */
    if (questoes == NULL || quantidade_questoes == 0)
    {
        return;
    }

    /* Configura os botoes */
    configurar_botoes();

    /* Mostra a tela inicial */
    tela_boas_vindas();

    /* Aguarda o usuario apertar um botao */
    aguardar_botao();

    /* Percorre todas as questoes */
    for (size_t i = 0; i < quantidade_questoes; i++)
    {
        executar_questao(&questoes[i]);
    }

    /* Finalizacao */
    tela_confirmacao(true);

    vTaskDelay(pdMS_TO_TICKS(2000));
}
