#pragma once
#include <stdint.h>
#include "esp_err.h"

/* Pinagem TFT LCD 2.4" paralelo 8 bits */
#define LCD_PIN_RST 4
#define LCD_PIN_CS  15
#define LCD_PIN_RS  2
#define LCD_PIN_WR  25
#define LCD_PIN_RD  27

#define LCD_PIN_D0  17
#define LCD_PIN_D1  21
#define LCD_PIN_D2  22
#define LCD_PIN_D3  12
#define LCD_PIN_D4  26
#define LCD_PIN_D5  13
#define LCD_PIN_D6  14
#define LCD_PIN_D7  16

#define DISP_W 240
#define DISP_H 320

#define RGB565(r, g, b) ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))

#define COR_PRETO    RGB565(0, 0, 0)
#define COR_BRANCO   RGB565(255, 255, 255)
#define COR_VERMELHO RGB565(255, 0, 0)
#define COR_VERDE    RGB565(0, 255, 0)
#define COR_AZUL     RGB565(0, 0, 255)

esp_err_t display_init(void);
void display_preencher(uint16_t cor);
void display_retangulo(int x, int y, int w, int h, uint16_t cor);
void display_circulo(int cx, int cy, int r, uint16_t cor);
void display_linha(int x0, int y0, int x1, int y1, int espessura, uint16_t cor);
int  display_texto(int x, int y, const char *texto, uint8_t escala, uint16_t fg, uint16_t bg);
int  display_paragrafo(int x, int y, int w, int h, const char *texto, uint8_t esc_max, uint16_t fg, uint16_t bg);
esp_err_t display_imagem_arquivo(int x, int y, int w, int h, const char *caminho);
void display_teste_cores(void);
