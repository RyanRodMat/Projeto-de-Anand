#pragma once
/*
 * Vemory - Telas da interface (o que a Naiemili chama na maquina de estados).
 */
#include <stdbool.h>
#include "esp_err.h"

/* Formato das fotos (combinar com o Ryan):
 *   RGB565 bruto, SEM cabecalho, FOTO_LADO x FOTO_LADO pixels
 *   => arquivo com exatamente FOTO_LADO * FOTO_LADO * 2 = 80000 bytes
 *   ex.: /spiffs/foto_01.rgb565
 */
#define FOTO_LADO 200

/* Tela inicial: "Vemory - Jogo da memoria - Aperte um botao para comecar". */
void tela_boas_vindas(void);

/*
 * Pergunta no topo, foto de UM familiar no centro e o nome embaixo.
 * O idoso passa de familiar em familiar com os botoes; a cada troca,
 * basta chamar de novo com a nova foto/nome.
 * Retorna ESP_OK se a foto foi exibida. Se o arquivo nao existir ou tiver
 * tamanho errado, desenha um quadro cinza "Sem foto" e devolve o erro.
 */
esp_err_t tela_foto_opcoes(const char *caminho_foto, const char *nome, const char *pergunta);

/* Acertou: verde com check. Errou: amarelo com carinha sorrindo (sem X, sem vermelho). */
void tela_confirmacao(bool acertou);
