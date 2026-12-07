#include "display.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "font5x7.h"

static const char *TAG = "display";

static const int PINOS_DADOS[8] = {
    LCD_PIN_D0, LCD_PIN_D1, LCD_PIN_D2, LCD_PIN_D3,
    LCD_PIN_D4, LCD_PIN_D5, LCD_PIN_D6, LCD_PIN_D7
};

static inline void escrever_bus8(uint8_t val)
{
    for (int i = 0; i < 8; i++) {
        gpio_set_level(PINOS_DADOS[i], (val >> i) & 1);
    }
    gpio_set_level(LCD_PIN_WR, 0);
    esp_rom_delay_us(1);
    gpio_set_level(LCD_PIN_WR, 1);
}

static void lcd_cmd(uint8_t cmd)
{
    gpio_set_level(LCD_PIN_CS, 0);
    gpio_set_level(LCD_PIN_RS, 0);
    escrever_bus8(cmd);
    gpio_set_level(LCD_PIN_CS, 1);
}

static void lcd_dado8(uint8_t dado)
{
    gpio_set_level(LCD_PIN_CS, 0);
    gpio_set_level(LCD_PIN_RS, 1);
    escrever_bus8(dado);
    gpio_set_level(LCD_PIN_CS, 1);
}

static void lcd_dado16(uint16_t dado)
{
    escrever_bus8(dado >> 8);
    escrever_bus8(dado & 0xFF);
}

static void abrir_janela(int x0, int y0, int x1, int y1)
{
    lcd_cmd(0x2A);
    lcd_dado8(x0 >> 8); lcd_dado8(x0 & 0xFF);
    lcd_dado8(x1 >> 8); lcd_dado8(x1 & 0xFF);

    lcd_cmd(0x2B);
    lcd_dado8(y0 >> 8); lcd_dado8(y0 & 0xFF);
    lcd_dado8(y1 >> 8); lcd_dado8(y1 & 0xFF);

    lcd_cmd(0x2C);
    gpio_set_level(LCD_PIN_CS, 0);
    gpio_set_level(LCD_PIN_RS, 1);
}

esp_err_t display_init(void)
{
    uint64_t mask = (1ULL << LCD_PIN_RST) | (1ULL << LCD_PIN_CS) |
                    (1ULL << LCD_PIN_RS)  | (1ULL << LCD_PIN_WR) | (1ULL << LCD_PIN_RD);
    for (int i = 0; i < 8; i++) mask |= (1ULL << PINOS_DADOS[i]);

    gpio_config_t io = { .pin_bit_mask = mask, .mode = GPIO_MODE_OUTPUT };
    gpio_config(&io);

    gpio_set_level(LCD_PIN_CS, 1);
    gpio_set_level(LCD_PIN_WR, 1);
    gpio_set_level(LCD_PIN_RD, 1);
    gpio_set_level(LCD_PIN_RS, 1);

    gpio_set_level(LCD_PIN_RST, 0);
    vTaskDelay(pdMS_TO_TICKS(80));
    gpio_set_level(LCD_PIN_RST, 1);
    vTaskDelay(pdMS_TO_TICKS(120));

    lcd_cmd(0x01); /* Software Reset */
    vTaskDelay(pdMS_TO_TICKS(120));

    lcd_cmd(0x36); lcd_dado8(0x48); /* Orientacao retrato + BGR */
    lcd_cmd(0x3A); lcd_dado8(0x55); /* Pixel 16 bits (RGB565) */
    lcd_cmd(0x11);                  /* Sleep Out */
    vTaskDelay(pdMS_TO_TICKS(120));
    lcd_cmd(0x29);                  /* Display ON */

    display_preencher(COR_PRETO);
    ESP_LOGI(TAG, "Display 8-bit pronto");
    return ESP_OK;
}

void display_retangulo(int x, int y, int w, int h, uint16_t cor)
{
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > DISP_W) w = DISP_W - x;
    if (y + h > DISP_H) h = DISP_H - y;
    if (w <= 0 || h <= 0) return;

    abrir_janela(x, y, x + w - 1, y + h - 1);
    uint32_t total = (uint32_t)w * (uint32_t)h;
    while (total--) lcd_dado16(cor);
    gpio_set_level(LCD_PIN_CS, 1);
}

void display_preencher(uint16_t cor)
{
    display_retangulo(0, 0, DISP_W, DISP_H, cor);
}

void display_circulo(int cx, int cy, int r, uint16_t cor)
{
    for (int dy = -r; dy <= r; dy++) {
        int w = (int)sqrtf((float)(r * r - dy * dy));
        display_retangulo(cx - w, cy + dy, 2 * w + 1, 1, cor);
    }
}

void display_linha(int x0, int y0, int x1, int y1, int esp, uint16_t cor)
{
    int dx = x1 - x0, dy = y1 - y0;
    int passos = abs(dx) > abs(dy) ? abs(dx) : abs(dy);
    if (passos == 0) passos = 1;
    for (int i = 0; i <= passos; i++) {
        int x = x0 + dx * i / passos;
        int y = y0 + dy * i / passos;
        display_retangulo(x - esp / 2, y - esp / 2, esp, esp, cor);
    }
}

void display_teste_cores(void)
{
    const uint16_t cores[5] = {COR_VERMELHO, COR_VERDE, COR_AZUL, COR_BRANCO, COR_PRETO};
    for (int i = 0; i < 5; i++) display_retangulo(0, i * 64, DISP_W, 64, cores[i]);
}

/* Conversao simples de UTF-8 (acentos PT-BR) para ASCII da fonte 5x7 */
static char prox_ascii(const char **s)
{
    const unsigned char *p = (const unsigned char *)*s;
    if (p[0] < 0x80) {
        *s += 1;
        return (p[0] >= 32 && p[0] <= 126) ? (char)p[0] : '?';
    }
    if (p[0] == 0xC3 && (p[1] & 0xC0) == 0x80) {
        *s += 2;
        switch (p[1]) {
            case 0xA0: case 0xA1: case 0xA2: case 0xA3: return 'a';
            case 0x80: case 0x81: case 0x82: case 0x83: return 'A';
            case 0xA9: case 0xAA: return 'e';
            case 0x89: case 0x8A: return 'E';
            case 0xAD: return 'i';
            case 0x8D: return 'I';
            case 0xB3: case 0xB4: case 0xB5: return 'o';
            case 0x93: case 0x94: case 0x95: return 'O';
            case 0xBA: return 'u';
            case 0x9A: return 'U';
            case 0xA7: return 'c';
            case 0x87: return 'C';
            default:   return '?';
        }
    }
    *s += 1;
    return '?';
}

static void desenhar_char(int x, int y, char c, uint8_t esc, uint16_t fg, uint16_t bg)
{
    int w = 6 * esc, h = 8 * esc;
    if (x < 0 || y < 0 || x + w > DISP_W || y + h > DISP_H) return;

    const uint8_t *col = &FONTE_5X7[(c - 32) * 5];
    abrir_janela(x, y, x + w - 1, y + h - 1);
    for (int py = 0; py < 8; py++) {
        for (int ry = 0; ry < esc; ry++) {
            for (int px = 0; px < 6; px++) {
                uint16_t cor = (px < 5 && ((col[px] >> py) & 1)) ? fg : bg;
                for (int rx = 0; rx < esc; rx++) lcd_dado16(cor);
            }
        }
    }
    gpio_set_level(LCD_PIN_CS, 1);
}

int display_texto(int x, int y, const char *texto, uint8_t esc, uint16_t fg, uint16_t bg)
{
    if (esc < 1) esc = 1;
    int n = 0;
    while (*texto) {
        char c = prox_ascii(&texto);
        desenhar_char(x + n * 6 * esc, y, c, esc, fg, bg);
        n++;
    }
    return n * 6 * esc;
}

int display_paragrafo(int x, int y, int w, int h, const char *texto,
                      uint8_t esc_max, uint16_t fg, uint16_t bg)
{
    char ascii[128] = {0};
    int len = 0;
    const char *p = texto;
    while (*p && len < 127) ascii[len++] = prox_ascii(&p);

    uint8_t esc = esc_max < 1 ? 1 : esc_max;
    char linhas[6][48];
    int nlin = 0;

    while (esc >= 1) {
        int max_c = (w - 8) / (6 * esc);
        if (max_c < 1) max_c = 1;
        nlin = 0;
        int pos = 0;
        while (pos < len && nlin < 6) {
            while (pos < len && ascii[pos] == ' ') pos++;
            if (pos >= len) break;
            int fim = pos, ultimo_esp = -1;
            while (fim < len && (fim - pos) < max_c) {
                if (ascii[fim] == ' ') ultimo_esp = fim;
                fim++;
            }
            if (fim < len && ascii[fim] != ' ' && ultimo_esp > pos) fim = ultimo_esp;
            int tam = fim - pos;
            if (tam > 47) tam = 47;
            memcpy(linhas[nlin], &ascii[pos], tam);
            linhas[nlin][tam] = '\0';
            nlin++;
            pos = fim;
        }
        if (pos >= len && nlin * 10 * esc <= h) break;
        esc--;
    }
    if (esc < 1) esc = 1;

    display_retangulo(x, y, w, h, bg);
    int alt_total = nlin * 10 * esc;
    int y0 = y + (h - alt_total) / 2;
    if (y0 < y) y0 = y;

    for (int i = 0; i < nlin; i++) {
        int larg = (int)strlen(linhas[i]) * 6 * esc;
        int xt = x + (w - larg) / 2;
        if (xt < x) xt = x;
        display_texto(xt, y0 + i * 10 * esc, linhas[i], esc, fg, bg);
    }
    return alt_total;
}

esp_err_t display_imagem_arquivo(int x, int y, int w, int h, const char *caminho)
{
    FILE *f = fopen(caminho, "rb");
    if (!f) return ESP_ERR_NOT_FOUND;

    uint8_t buf[512];
    abrir_janela(x, y, x + w - 1, y + h - 1);
    size_t lido;
    while ((lido = fread(buf, 1, sizeof(buf), f)) > 0) {
        for (size_t i = 0; i < lido; i++) escrever_bus8(buf[i]);
    }
    gpio_set_level(LCD_PIN_CS, 1);
    fclose(f);
    return ESP_OK;
}
