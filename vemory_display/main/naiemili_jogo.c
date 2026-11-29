#include "naiemili_jogo.h"
#include <stdbool.h>
#include <stddef.h>
#include "esp_err.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "telas.h"

// Botoes do jogo
#define BOTAO_PROXIMO GPIO_NUM_25
#define BOTAO_SELECIONAR GPIO_NUM_26
#define TEMPO_BOTAO 50
#define TEMPO_RESPOSTA 1200
#define TEMPO_FINAL 3000

static const char *tag = "NAIEMILI";
static int pontos = 0;

// Conf. os botoes
static esp_err_t configurar_botoes(void){ 
    gpio_config_t botoes = {
    .pin_bit_mask = (1ULL << BOTAO_PROXIMO) |
                    (1ULL << BOTAO_SELECIONAR),
    .mode = GPIO_MODE_INPUT,
    .pull_up_en = GPIO_PULLUP_ENABLE,
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
    .intr_type = GPIO_INTR_DISABLE, };
    
esp_err_t erro = gpio_config(&botoes);
    if (erro != ESP_OK) {
        ESP_LOGE(tag, "Erro ao configurar os botoes");
        return erro; }
    ESP_LOGI(tag, "Botoes configurados");
    return ESP_OK; }

// Espera um botão ser apertado
static int esperar_botao(void) {
 while (1) {
 if (gpio_get_level(BOTAO_PROXIMO) == 0) {
     vTaskDelay(pdMS_TO_TICKS(TEMPO_BOTAO));

 if (gpio_get_level(BOTAO_PROXIMO) == 0) {
     while (gpio_get_level(BOTAO_PROXIMO) == 0) {
            vTaskDelay(pdMS_TO_TICKS(10)); }
return 1; }
}
  if (gpio_get_level(BOTAO_SELECIONAR) == 0) {
       vTaskDelay(pdMS_TO_TICKS(TEMPO_BOTAO));
  if (gpio_get_level(BOTAO_SELECIONAR) == 0) {
      
 while (gpio_get_level(BOTAO_SELECIONAR) == 0) {
        vTaskDelay(pdMS_TO_TICKS(10)); }
       
 return 2; }
}

vTaskDelay(pdMS_TO_TICKS(10)); }
}
// Confere se a pergunta esta correta 
static bool pergunta_valida(const NaiemiliQuestao *pergunta) {
    if (pergunta == NULL ||
    pergunta->opcoes == NULL ||
    pergunta->quantidade_opcoes == 0) {
    return false; }

for (size_t i = 0; i < pergunta->quantidade_opcoes; i++) {
const NaiemiliOpcao *opcao = &pergunta->opcoes[i];
if (opcao->caminho_foto == NULL ||
    opcao->nome == NULL ||
    opcao->pergunta == NULL) {
    return false; }

if (opcao->resposta_correta) {
return true; } }
 return false; }

// Mostra a opcao na tela
static void mostrar_opcao(const NaiemiliOpcao *opcao) {
    
if (opcao == NULL) {
return; }
tela_foto_opcoes(
opcao->caminho_foto,
opcao->nome,
opcao->pergunta );}

// Controla a pergunta
static bool jogar_pergunta(const NaiemiliQuestao *pergunta) {
if (!pergunta_valida(pergunta)) {
    ESP_LOGE(tag, "Pergunta invalida");
    return false; }

size_t opcao = 0;
mostrar_opcao(&pergunta->opcoes[opcao]);
    
while (1) {
int botao = esperar_botao();
    
// Vai para a proxima opcao
if (botao == 1) {
opcao++;
if (opcao >= pergunta->quantidade_opcoes) {
opcao = 0; }

mostrar_opcao(&pergunta->opcoes[opcao]); }

// Escolhe a resposta
else if (botao == 2) {
bool acertou = pergunta->opcoes[opcao].resposta_correta;
tela_confirmacao(acertou);
vTaskDelay(pdMS_TO_TICKS(TEMPO_RESPOSTA));
    
if (acertou) {
pontos++;
ESP_LOGI(tag, "Voce acertou!");
ESP_LOGI(tag, "Pontos: %d", pontos);
return true; }

ESP_LOGI(tag, "Resposta errada. Tente novamente.");
 mostrar_opcao(&pergunta->opcoes[opcao]); } } }

// Mostra o resultado final
static void fim_do_jogo(size_t total){
ESP_LOGI(tag, "Jogo finalizado!");
ESP_LOGI(tag, "Pontos: %d de %u",
pontos, (unsigned int) total);
tela_confirmacao(true);
vTaskDelay(pdMS_TO_TICKS(TEMPO_FINAL)); }

// Inicia o jogo
void naiemili_jogo_iniciar(
const NaiemiliQuestao *questoes,
size_t quantidade_questoes) 
{
 if (questoes == NULL || quantidade_questoes == 0) {
    ESP_LOGE(tag, "Nenhuma pergunta cadastrada");
    return; }

    pontos = 0;
ESP_LOGI(tag, "Iniciando o jogo");
if (configurar_botoes() != ESP_OK) {
return; }

tela_boas_vindas();
ESP_LOGI(tag, "Aperte um botao para comecar");
esperar_botao();
    
for (size_t i = 0; i < quantidade_questoes; i++) {
ESP_LOGI(tag, "Pergunta %u de %u",
        (unsigned int)(i + 1),
        (unsigned int) quantidade_questoes);
         bool resultado = jogar_pergunta(&questoes[i]);

if (!resultado) {
    ESP_LOGE(tag, "Erro na pergunta %u",
        (unsigned int)(i + 1)); }
}
fim_do_jogo(quantidade_questoes);
ESP_LOGI(tag, "Fim do jogo");
}
