
/*
 * Vemory - Logica principal do jogo
 *
 * Responsavel: Naiemili
 *
 * Funcoes:
 * - Configuracao dos botoes;
 * - Navegacao entre familiares;
 * - Selecao das respostas;
 * - Verificacao de acertos e erros;
 * - Contagem de pontos;
 * - Controle das questoes;
 * - Finalizacao do jogo.
 *
 * Integracao:
 * - Leticia: responsavel pelas telas e pelo display.
 * - Naiemili: responsavel pela logica do jogo e pelos botoes.
 * - Ryan: responsavel pela montagem do SPIFFS e arquivos das fotos.
 */

#include "naiemili_jogo.h"

#include <stdbool.h>
#include <stddef.h>

#include "esp_err.h"
#include "esp_log.h"

#include "telas.h"
#include "driver/gpio.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/* ---------------- CONFIGURACAO GERAL ---------------- */

static const char *TAG = "NAIEMILI_JOGO";

#define BOTAO_PROXIMO       GPIO_NUM_25
#define BOTAO_SELECIONAR    GPIO_NUM_26

#define TEMPO_DEBOUNCE_MS   50
#define TEMPO_MENSAGEM_MS   1200
#define TEMPO_FINAL_MS      3000

/* ---------------- VARIAVEIS DO JOGO ---------------- */

static int pontuacao = 0;

/* ---------------- CONFIGURACAO DOS BOTOES ---------------- */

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

    esp_err_t resultado = gpio_config(&config);

    if (resultado != ESP_OK) {
        ESP_LOGE(TAG, "Erro ao configurar os botoes: %s",
                 esp_err_to_name(resultado));
        return resultado;
    }

    ESP_LOGI(TAG, "Botoes configurados com sucesso.");

    return ESP_OK;
}

/* ---------------- LEITURA DOS BOTOES ---------------- */

/*
 * Retornos:
 * 1 = botao proximo
 * 2 = botao selecionar
 */

static int aguardar_botao(void)
{
    while (1) {

        /* Verifica o botao PROXIMO */

        if (gpio_get_level(BOTAO_PROXIMO) == 0) {

            vTaskDelay(pdMS_TO_TICKS(TEMPO_DEBOUNCE_MS));

            if (gpio_get_level(BOTAO_PROXIMO) == 0) {

                while (gpio_get_level(BOTAO_PROXIMO) == 0) {
                    vTaskDelay(pdMS_TO_TICKS(10));
                }

                return 1;
            }
        }

        /* Verifica o botao SELECIONAR */

        if (gpio_get_level(BOTAO_SELECIONAR) == 0) {

            vTaskDelay(pdMS_TO_TICKS(TEMPO_DEBOUNCE_MS));

            if (gpio_get_level(BOTAO_SELECIONAR) == 0) {

                while (gpio_get_level(BOTAO_SELECIONAR) == 0) {
                    vTaskDelay(pdMS_TO_TICKS(10));
                }

                return 2;
            }
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

/* ---------------- VALIDACAO DAS QUESTOES ---------------- */

/*
 * Verifica se a questao possui pelo menos
 * uma opcao com resposta correta.
 */

static bool questao_valida(const NaiemiliQuestao *questao)
{
    if (questao == NULL ||
        questao->opcoes == NULL ||
        questao->quantidade_opcoes == 0) {

        return false;
    }

    for (size_t i = 0; i < questao->quantidade_opcoes; i++) {

        const NaiemiliOpcao *opcao = &questao->opcoes[i];

        if (opcao->caminho_foto == NULL ||
            opcao->nome == NULL ||
            opcao->pergunta == NULL) {

            return false;
        }

        if (opcao->resposta_correta) {
            return true;
        }
    }

    return false;
}

/* ---------------- EXIBICAO DA OPCAO ---------------- */

static void mostrar_opcao(const NaiemiliOpcao *opcao)
{
    if (opcao == NULL) {
        return;
    }

    /* Exibicao feita pelas funcoes da Leticia */

    tela_foto_opcoes(
        opcao->caminho_foto,
        opcao->nome,
        opcao->pergunta
    );
}

/* ---------------- LOGICA DE CADA QUESTAO ---------------- */

/*
 * Retorna:
 * true  = questao respondida corretamente.
 * false = questao invalida.
 */

static bool executar_questao(const NaiemiliQuestao *questao)
{
    if (!questao_valida(questao)) {

        ESP_LOGE(TAG, "Questao invalida.");

        return false;
    }

    size_t opcao_atual = 0;

    /* Mostra a primeira opcao */

    mostrar_opcao(&questao->opcoes[opcao_atual]);

    while (1) {

        int botao = aguardar_botao();

        /* ---------------- PROXIMA OPCAO ---------------- */

        if (botao == 1) {

            opcao_atual++;

            if (opcao_atual >= questao->quantidade_opcoes) {
                opcao_atual = 0;
            }

            ESP_LOGI(TAG, "Opcao atual: %s",
                     questao->opcoes[opcao_atual].nome);

            mostrar_opcao(&questao->opcoes[opcao_atual]);
        }

        /* ---------------- SELECIONAR RESPOSTA ---------------- */

        else if (botao == 2) {

            bool acertou =
                questao->opcoes[opcao_atual].resposta_correta;

            /* Mostra a tela de resultado da Leticia */

            tela_confirmacao(acertou);

            vTaskDelay(
                pdMS_TO_TICKS(TEMPO_MENSAGEM_MS)
            );

            /* Se acertar, soma um ponto */

            if (acertou) {

                pontuacao++;

                ESP_LOGI(TAG, "Resposta correta!");
                ESP_LOGI(TAG, "Pontuacao atual: %d", pontuacao);

                return true;
            }

            /* Se errar, continua na mesma questao */

            ESP_LOGI(TAG, "Resposta incorreta. Tente novamente.");

            mostrar_opcao(&questao->opcoes[opcao_atual]);
        }
    }
}

/* ---------------- FINALIZACAO DO JOGO ---------------- */

static void finalizar_jogo(size_t total_questoes)
{
    ESP_LOGI(TAG, "--------------------------------");
    ESP_LOGI(TAG, "JOGO FINALIZADO!");
    ESP_LOGI(TAG, "Pontuacao: %d de %u",
             pontuacao,
             (unsigned int) total_questoes);
    ESP_LOGI(TAG, "--------------------------------");

    /*
     * Utiliza a tela de confirmacao da Leticia
     * para indicar a finalizacao.
     *
     * A pontuacao fica registrada no monitor serial.
     * Uma tela especifica de pontuacao pode ser adicionada
     * posteriormente pela equipe de interface.
     */

    tela_confirmacao(true);

    vTaskDelay(
        pdMS_TO_TICKS(TEMPO_FINAL_MS)
    );
}

/* ---------------- INICIO DO JOGO ---------------- */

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

    /* Reinicia a pontuacao */

    pontuacao = 0;

    ESP_LOGI(TAG, "Iniciando o Vemory.");

    /* Configura os botoes */

    esp_err_t resultado = configurar_botoes();

    if (resultado != ESP_OK) {
        return;
    }

    /* Mostra a tela inicial da Leticia */

    tela_boas_vindas();

    ESP_LOGI(TAG, "Aguardando inicio do jogo.");

    /* Aguarda o usuario apertar um botao */

    aguardar_botao();

    /* Percorre todas as questoes */

    for (size_t i = 0; i < quantidade_questoes; i++) {

        ESP_LOGI(TAG, "Questao %u de %u",
                 (unsigned int)(i + 1),
                 (unsigned int)quantidade_questoes);

        bool resultado_questao = executar_questao(&questoes[i]);

        if (!resultado_questao) {

            ESP_LOGE(TAG, "Nao foi possivel executar a questao %u.",
                     (unsigned int)(i + 1));

            continue;
        }
    }

    /* Finaliza o jogo */

    finalizar_jogo(quantidade_questoes);

    ESP_LOGI(TAG, "Fim da execucao do jogo.");
}
