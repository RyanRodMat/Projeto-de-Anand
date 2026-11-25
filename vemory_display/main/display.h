#pragma once
/*
 * Vemory - Driver do display ILI9341 (SPI) em C puro / ESP-IDF 5.x
 * Responsavel: Leticia (Display e Interface Visual)
 */
#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

/* ========================= PINAGEM (VSPI) =========================
 * Se mudar algum pino, avise o resto do grupo!
 * O touch do modulo NAO e usado. O pino SDO/MISO do display tambem nao
 * (so escrevemos no display), entao o GPIO19 fica livre.
 */
#define DISP_PIN_SCLK 18
#define DISP_PIN_MOSI 23
#define DISP_PIN_MISO -1
#define DISP_PIN_CS   5
#define DISP_PIN_DC   21
#define DISP_PIN_RST  22

/* Se a tela mostrar "chuvisco"/ruido por causa dos jumpers, reduza p/ 10 MHz. */
#define DISP_SPI_FREQ_HZ (20 * 1000 * 1000)

/* Tela em pe (retrato) */
#define DISP_W 240
#define DISP_H 320

/* Ordem dos bytes das imagens RGB565 gravadas em arquivo:
 *   0 = byte ALTO primeiro (big-endian), ja pronto pro display
 *   1 = byte BAIXO primeiro (little-endian): o driver troca os bytes
 * Se as cores das fotos ficarem estranhas, troque este valor.
 */
#define IMG_TROCAR_BYTES 0

/* ========================= CORES (RGB565) ========================= */
#define RGB565(r, g, b) ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))

#define COR_PRETO    RGB565(0, 0, 0)
#define COR_BRANCO   RGB565(255, 255, 255)
#define COR_VERMELHO RGB565(255, 0, 0)
#define COR_VERDE    RGB565(0, 255, 0)
#define COR_AZUL     RGB565(0, 0, 255)

/* ========================= API ========================= */

/* Inicializa SPI + ILI9341. Chamar uma vez, antes de qualquer outra funcao. */
esp_err_t display_init(void);

/* Primitivas */
void display_preencher(uint16_t cor);
void display_retangulo(int x, int y, int w, int h, uint16_t cor);
void display_circulo(int cx, int cy, int r, uint16_t cor);
void display_linha(int x0, int y0, int x1, int y1, int espessura, uint16_t cor);

/*
 * Texto (fonte 5x7 ampliada por 'escala', 1..6). Aceita UTF-8 com acentos
 * do portugues (á à â ã é ê í ó ô õ ú ç e maiusculas). Cada caractere ocupa
 * 6*escala px de largura e 11*escala px de altura.
 * Retorna a largura desenhada em pixels.
 */
int display_texto(int x, int y, const char *texto, uint8_t escala, uint16_t fg, uint16_t bg);
int display_largura_texto(const char *texto, uint8_t escala);

/*
 * Paragrafo centralizado dentro do retangulo (x,y,w,h): preenche o retangulo
 * com 'bg', quebra linhas por palavra e escolhe a MAIOR escala (ate esc_max)
 * em que o texto cabe. Retorna a altura do texto desenhado.
 */
int display_paragrafo(int x, int y, int w, int h, const char *texto,
                      uint8_t esc_max, uint16_t fg, uint16_t bg);

/*
 * Desenha imagem RGB565 bruta (sem cabecalho, w*h*2 bytes) lida de um arquivo
 * (ex.: "/spiffs/foto_01.rgb565"). Le em pedacos: nao precisa carregar a
 * foto inteira na RAM. Retorna ESP_ERR_NOT_FOUND se o arquivo nao abre e
 * ESP_ERR_INVALID_SIZE se o tamanho do arquivo nao bate com w*h*2.
 */
esp_err_t display_imagem_arquivo(int x, int y, int w, int h, const char *caminho);

/* Barras vermelho/verde/azul/branco/preto para conferir cores na 1a ligacao. */
void display_teste_cores(void);
