/*
 * Vemory - Driver do display ILI9341 (SPI) em C puro / ESP-IDF 5.x
 */
#include "display.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_attr.h"
#include "esp_check.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#include "font5x7.h"

static const char *TAG = "display";

/* ---------------------------- Configuracoes internas ---------------------------- */
#define SPI_HOST_DISPLAY SPI3_HOST /* VSPI: pinos 18/23/5 sao os nativos (IOMUX) */

#define BUF_PIXELS 2560            /* buffer DMA compartilhado (5120 bytes)       */
#define MAX_CHUNK  (BUF_PIXELS * 2)

#define ESCALA_MAX  6
#define CELULA_L    6              /* 5 colunas da letra + 1 de espaco            */
#define CELULA_A    11             /* 3 linhas p/ acento + 8 linhas da letra      */
#define PASSO_LINHA 13             /* distancia entre linhas (x escala)           */
#define MARGEM      4
#define MAX_LINHAS  8

static spi_device_handle_t s_spi;
static SemaphoreHandle_t s_mtx;
DMA_ATTR static uint16_t s_buf[BUF_PIXELS];

/* Varias tasks (ex.: logica do jogo) podem chamar o display: travamos com mutex recursivo. */
#define TRAVAR()    xSemaphoreTakeRecursive(s_mtx, portMAX_DELAY)
#define DESTRAVAR() xSemaphoreGiveRecursive(s_mtx)

/* ILI9341 espera cada pixel com o byte ALTO primeiro; o ESP32 e little-endian. */
static inline uint16_t sw(uint16_t c) { return (uint16_t)((c >> 8) | (c << 8)); }

/* ---------------------------- Camada SPI ---------------------------- */
static void IRAM_ATTR lcd_pre_cb(spi_transaction_t *t)
{
    /* t->user: 0 = comando (DC baixo), 1 = dado (DC alto) */
    gpio_set_level(DISP_PIN_DC, (int)(intptr_t)t->user);
}

static void lcd_cmd(uint8_t cmd)
{
    spi_transaction_t t = {0};
    t.length = 8;
    t.flags = SPI_TRANS_USE_TXDATA;
    t.tx_data[0] = cmd;
    t.user = (void *)0;
    esp_err_t r = spi_device_polling_transmit(s_spi, &t);
    if (r != ESP_OK) ESP_LOGE(TAG, "falha SPI (cmd 0x%02X): %s", cmd, esp_err_to_name(r));
}

static void lcd_data(const void *data, size_t len)
{
    const uint8_t *p = (const uint8_t *)data;
    while (len) {
        size_t n = len > MAX_CHUNK ? MAX_CHUNK : len;
        spi_transaction_t t = {0};
        t.length = n * 8;
        t.user = (void *)1;
        if (n <= 4) {
            t.flags = SPI_TRANS_USE_TXDATA;
            memcpy(t.tx_data, p, n);
        } else {
            t.tx_buffer = p;
        }
        esp_err_t r = spi_device_polling_transmit(s_spi, &t);
        if (r != ESP_OK) {
            ESP_LOGE(TAG, "falha SPI (dados): %s", esp_err_to_name(r));
            return;
        }
        p += n;
        len -= n;
    }
}

/* Define a janela de escrita e deixa o display pronto para receber pixels. */
static void set_janela(int x0, int y0, int x1, int y1)
{
    uint8_t d[4];
    d[0] = x0 >> 8; d[1] = x0 & 0xFF; d[2] = x1 >> 8; d[3] = x1 & 0xFF;
    lcd_cmd(0x2A); lcd_data(d, 4);                 /* coluna */
    d[0] = y0 >> 8; d[1] = y0 & 0xFF; d[2] = y1 >> 8; d[3] = y1 & 0xFF;
    lcd_cmd(0x2B); lcd_data(d, 4);                 /* linha  */
    lcd_cmd(0x2C);                                 /* escrever na memoria */
}

/* ---------------------------- Inicializacao ---------------------------- */
typedef struct {
    uint8_t  cmd;
    uint8_t  dados[15];
    uint8_t  n;
    uint16_t espera_ms;
} cmd_init_t;

/* Sequencia de inicializacao padrao do ILI9341 (a mesma usada pela Adafruit). */
static const cmd_init_t INIT_CMDS[] = {
    {0xEF, {0x03, 0x80, 0x02}, 3, 0},
    {0xCF, {0x00, 0xC1, 0x30}, 3, 0},
    {0xED, {0x64, 0x03, 0x12, 0x81}, 4, 0},
    {0xE8, {0x85, 0x00, 0x78}, 3, 0},
    {0xCB, {0x39, 0x2C, 0x00, 0x34, 0x02}, 5, 0},
    {0xF7, {0x20}, 1, 0},
    {0xEA, {0x00, 0x00}, 2, 0},
    {0xC0, {0x23}, 1, 0},               /* Power control 1 */
    {0xC1, {0x10}, 1, 0},               /* Power control 2 */
    {0xC5, {0x3E, 0x28}, 2, 0},         /* VCOM 1 */
    {0xC7, {0x86}, 1, 0},               /* VCOM 2 */
    /* MADCTL: 0x48 = retrato, espelhado em X, ordem BGR.
     * Se a imagem sair espelhada: tente 0x08. Se vermelho/azul trocados: tente 0x40. */
    {0x36, {0x48}, 1, 0},
    {0x37, {0x00}, 1, 0},               /* scroll vertical = 0 */
    {0x3A, {0x55}, 1, 0},               /* 16 bits por pixel (RGB565) */
    {0xB1, {0x00, 0x18}, 2, 0},         /* taxa de quadros */
    {0xB6, {0x08, 0x82, 0x27}, 3, 0},   /* display function control */
    {0xF2, {0x00}, 1, 0},
    {0x26, {0x01}, 1, 0},               /* gamma */
    {0xE0, {0x0F, 0x31, 0x2B, 0x0C, 0x0E, 0x08, 0x4E, 0xF1, 0x37, 0x07, 0x10, 0x03, 0x0E, 0x09, 0x00}, 15, 0},
    {0xE1, {0x00, 0x0E, 0x14, 0x03, 0x11, 0x07, 0x31, 0xC1, 0x48, 0x08, 0x0F, 0x0C, 0x31, 0x36, 0x0F}, 15, 0},
    {0x11, {0}, 0, 120},                /* sair do modo sleep */
    {0x29, {0}, 0, 20},                 /* ligar o display */
};

esp_err_t display_init(void)
{
    s_mtx = xSemaphoreCreateRecursiveMutex();
    ESP_RETURN_ON_FALSE(s_mtx, ESP_ERR_NO_MEM, TAG, "sem memoria p/ mutex");

    gpio_config_t io = {
        .pin_bit_mask = (1ULL << DISP_PIN_DC) | (1ULL << DISP_PIN_RST),
        .mode = GPIO_MODE_OUTPUT,
    };
    ESP_RETURN_ON_ERROR(gpio_config(&io), TAG, "gpio_config");

    spi_bus_config_t bus = {
        .mosi_io_num = DISP_PIN_MOSI,
        .miso_io_num = DISP_PIN_MISO,
        .sclk_io_num = DISP_PIN_SCLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = MAX_CHUNK,
    };
    ESP_RETURN_ON_ERROR(spi_bus_initialize(SPI_HOST_DISPLAY, &bus, SPI_DMA_CH_AUTO), TAG, "spi_bus_initialize");

    spi_device_interface_config_t dev = {
        .clock_speed_hz = DISP_SPI_FREQ_HZ,
        .mode = 0,
        .spics_io_num = DISP_PIN_CS,
        .queue_size = 7,
        .pre_cb = lcd_pre_cb,
    };
    ESP_RETURN_ON_ERROR(spi_bus_add_device(SPI_HOST_DISPLAY, &dev, &s_spi), TAG, "spi_bus_add_device");

    /* Reset por hardware */
    gpio_set_level(DISP_PIN_RST, 0);
    vTaskDelay(pdMS_TO_TICKS(100));
    gpio_set_level(DISP_PIN_RST, 1);
    vTaskDelay(pdMS_TO_TICKS(120));

    lcd_cmd(0x01);                      /* software reset */
    vTaskDelay(pdMS_TO_TICKS(150));

    for (size_t i = 0; i < sizeof(INIT_CMDS) / sizeof(INIT_CMDS[0]); i++) {
        const cmd_init_t *c = &INIT_CMDS[i];
        lcd_cmd(c->cmd);
        if (c->n) {
            uint8_t tmp[15];            /* copia p/ RAM: o DMA nao le da flash */
            memcpy(tmp, c->dados, c->n);
            lcd_data(tmp, c->n);
        }
        if (c->espera_ms) vTaskDelay(pdMS_TO_TICKS(c->espera_ms));
    }

    display_preencher(COR_PRETO);
    ESP_LOGI(TAG, "ILI9341 pronto (%dx%d)", DISP_W, DISP_H);
    return ESP_OK;
}

/* ---------------------------- Primitivas ---------------------------- */
void display_retangulo(int x, int y, int w, int h, uint16_t cor)
{
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > DISP_W) w = DISP_W - x;
    if (y + h > DISP_H) h = DISP_H - y;
    if (w <= 0 || h <= 0) return;

    TRAVAR();
    uint32_t total = (uint32_t)w * (uint32_t)h;
    uint16_t c = sw(cor);
    size_t n = total < BUF_PIXELS ? total : BUF_PIXELS;
    for (size_t i = 0; i < n; i++) s_buf[i] = c;

    set_janela(x, y, x + w - 1, y + h - 1);
    while (total) {
        size_t k = total < BUF_PIXELS ? total : BUF_PIXELS;
        lcd_data(s_buf, k * 2);
        total -= k;
    }
    DESTRAVAR();
}

void display_preencher(uint16_t cor)
{
    display_retangulo(0, 0, DISP_W, DISP_H, cor);
}

void display_circulo(int cx, int cy, int r, uint16_t cor)
{
    TRAVAR();
    for (int dy = -r; dy <= r; dy++) {
        int w = (int)sqrtf((float)(r * r - dy * dy));
        display_retangulo(cx - w, cy + dy, 2 * w + 1, 1, cor);
    }
    DESTRAVAR();
}

void display_linha(int x0, int y0, int x1, int y1, int espessura, uint16_t cor)
{
    TRAVAR();
    int dx = x1 - x0, dy = y1 - y0;
    int n = abs(dx) > abs(dy) ? abs(dx) : abs(dy);
    int passo = espessura / 3;
    if (passo < 1) passo = 1;
    if (n > 0) {
        for (int i = 0; i <= n; i += passo) {
            int x = x0 + dx * i / n;
            int y = y0 + dy * i / n;
            display_retangulo(x - espessura / 2, y - espessura / 2, espessura, espessura, cor);
        }
    }
    display_retangulo(x1 - espessura / 2, y1 - espessura / 2, espessura, espessura, cor);
    DESTRAVAR();
}

void display_teste_cores(void)
{
    const uint16_t barras[5] = {COR_VERMELHO, COR_VERDE, COR_AZUL, COR_BRANCO, COR_PRETO};
    TRAVAR();
    for (int i = 0; i < 5; i++) display_retangulo(0, i * 64, DISP_W, 64, barras[i]);
    DESTRAVAR();
}

/* ---------------------------- Texto ---------------------------- */
enum { AC_NENHUM = 0, AC_AGUDO, AC_GRAVE, AC_CIRC, AC_TIL, AC_CEDILHA };

typedef struct {
    uint16_t cp;      /* codepoint Unicode */
    char     base;    /* letra ASCII base  */
    uint8_t  acento;
} mapa_acento_t;

static const mapa_acento_t MAPA[] = {
    {0xE1, 'a', AC_AGUDO}, {0xE0, 'a', AC_GRAVE}, {0xE2, 'a', AC_CIRC}, {0xE3, 'a', AC_TIL},
    {0xE9, 'e', AC_AGUDO}, {0xEA, 'e', AC_CIRC},
    {0xED, 'i', AC_AGUDO},
    {0xF3, 'o', AC_AGUDO}, {0xF4, 'o', AC_CIRC}, {0xF5, 'o', AC_TIL},
    {0xFA, 'u', AC_AGUDO}, {0xE7, 'c', AC_CEDILHA},
    {0xC1, 'A', AC_AGUDO}, {0xC0, 'A', AC_GRAVE}, {0xC2, 'A', AC_CIRC}, {0xC3, 'A', AC_TIL},
    {0xC9, 'E', AC_AGUDO}, {0xCA, 'E', AC_CIRC},
    {0xCD, 'I', AC_AGUDO},
    {0xD3, 'O', AC_AGUDO}, {0xD4, 'O', AC_CIRC}, {0xD5, 'O', AC_TIL},
    {0xDA, 'U', AC_AGUDO}, {0xC7, 'C', AC_CEDILHA},
};

/* Le o proximo caractere UTF-8 e avanca o ponteiro. */
static uint32_t utf8_prox(const char **s)
{
    const unsigned char *p = (const unsigned char *)*s;
    uint32_t cp;
    if (p[0] < 0x80) {
        cp = p[0]; *s += 1;
    } else if ((p[0] & 0xE0) == 0xC0 && (p[1] & 0xC0) == 0x80) {
        cp = ((uint32_t)(p[0] & 0x1F) << 6) | (p[1] & 0x3F); *s += 2;
    } else if ((p[0] & 0xF0) == 0xE0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80) {
        cp = '?'; *s += 3;
    } else if ((p[0] & 0xF8) == 0xF0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80 && (p[3] & 0xC0) == 0x80) {
        cp = '?'; *s += 4;
    } else {
        cp = '?'; *s += 1;
    }
    return cp;
}

/*
 * Desenha 1 caractere numa celula de 6*esc x 11*esc pixels (fundo opaco).
 * Montamos a celula num buffer e mandamos tudo em uma unica transacao SPI.
 * Colunas da letra ficam deslocadas 3 linhas para baixo, deixando espaco em cima p/ acentos.
 */
static void glifo(int x, int y, uint32_t cp, uint8_t esc, uint16_t fg, uint16_t bg)
{
    char base = '?';
    uint8_t ac = AC_NENHUM;
    if (cp >= 32 && cp <= 126) {
        base = (char)cp;
    } else {
        for (size_t i = 0; i < sizeof(MAPA) / sizeof(MAPA[0]); i++) {
            if (MAPA[i].cp == cp) { base = MAPA[i].base; ac = MAPA[i].acento; break; }
        }
    }

    const int W = CELULA_L * esc, H = CELULA_A * esc;
    if (x < 0 || y < 0 || x + W > DISP_W || y + H > DISP_H) return;

    uint16_t col[5];
    const uint8_t *g = &FONTE_5X7[(base - 32) * 5];
    for (int c = 0; c < 5; c++) col[c] = (uint16_t)g[c] << 3;

    if (ac != AC_NENHUM) {
        const bool maius = (base >= 'A' && base <= 'Z');
        const int lb = maius ? 0 : 2;                 /* linha onde comeca o acento */
        if (base == 'i') {
            for (int c = 0; c < 5; c++) col[c] &= (uint16_t)~(1u << 3); /* tira o pingo do i */
        }
        switch (ac) {
        case AC_AGUDO: col[2] |= 0x02 << lb; col[3] |= 0x01 << lb; break;
        case AC_GRAVE: col[1] |= 0x01 << lb; col[2] |= 0x02 << lb; break;
        case AC_CIRC:  col[1] |= 0x02 << lb; col[2] |= 0x01 << lb; col[3] |= 0x02 << lb; break;
        case AC_TIL:   col[0] |= 0x02 << lb; col[1] |= 0x01 << lb; col[2] |= 0x02 << lb; col[3] |= 0x01 << lb; break;
        case AC_CEDILHA: col[2] |= (1u << 10); break;
        default: break;
        }
    }

    const uint16_t F = sw(fg), B = sw(bg);
    for (int r = 0; r < CELULA_A; r++) {
        for (int c = 0; c < CELULA_L; c++) {
            uint16_t px = (c < 5 && ((col[c] >> r) & 1)) ? F : B;
            for (int dy = 0; dy < esc; dy++)
                for (int dx = 0; dx < esc; dx++)
                    s_buf[(r * esc + dy) * W + c * esc + dx] = px;
        }
    }
    set_janela(x, y, x + W - 1, y + H - 1);
    lcd_data(s_buf, (size_t)W * H * 2);
}

static int desenhar_trecho(int x, int y, const char *ini, int bytes, uint8_t esc, uint16_t fg, uint16_t bg)
{
    const char *p = ini, *fim = ini + bytes;
    int n = 0;
    while (p < fim) {
        uint32_t cp = utf8_prox(&p);
        glifo(x + n * CELULA_L * esc, y, cp, esc, fg, bg);
        n++;
    }
    return n;
}

static int contar_glifos(const char *ini, int bytes)
{
    const char *p = ini, *fim = ini + bytes;
    int n = 0;
    while (p < fim) { utf8_prox(&p); n++; }
    return n;
}

static uint8_t limitar_escala(uint8_t e)
{
    if (e < 1) return 1;
    if (e > ESCALA_MAX) return ESCALA_MAX;
    return e;
}

int display_largura_texto(const char *texto, uint8_t escala)
{
    escala = limitar_escala(escala);
    int n = contar_glifos(texto, (int)strlen(texto));
    return n > 0 ? n * CELULA_L * escala - escala : 0;
}

int display_texto(int x, int y, const char *texto, uint8_t escala, uint16_t fg, uint16_t bg)
{
    escala = limitar_escala(escala);
    TRAVAR();
    int n = desenhar_trecho(x, y, texto, (int)strlen(texto), escala, fg, bg);
    DESTRAVAR();
    return n > 0 ? n * CELULA_L * escala - escala : 0;
}

/* ---------------------------- Paragrafo com quebra de linha ---------------------------- */
typedef struct {
    const char *ini;
    int bytes;
} linha_t;

/* Quebra o texto por palavras. Retorna o total de linhas necessarias
 * (guarda no maximo 'maxL' delas em L). */
static int quebrar(const char *t, int max_chars, linha_t *L, int maxL)
{
    int n = 0;
    const char *p = t, *ini = NULL, *fim = NULL;
    int chars_linha = 0;

    while (*p) {
        while (*p == ' ') p++;
        if (!*p) break;
        const char *pi = p;
        int cw = 0;
        while (*p && *p != ' ') { utf8_prox(&p); cw++; }

        if (!ini) {
            ini = pi; fim = p; chars_linha = cw;
        } else if (chars_linha + 1 + cw <= max_chars) {
            fim = p; chars_linha += 1 + cw;
        } else {
            if (n < maxL) { L[n].ini = ini; L[n].bytes = (int)(fim - ini); }
            n++;
            ini = pi; fim = p; chars_linha = cw;
        }
    }
    if (ini) {
        if (n < maxL) { L[n].ini = ini; L[n].bytes = (int)(fim - ini); }
        n++;
    }
    return n;
}

static int altura_linhas(int n, uint8_t esc)
{
    return n > 0 ? (n - 1) * PASSO_LINHA * esc + CELULA_A * esc : 0;
}

int display_paragrafo(int x, int y, int w, int h, const char *texto,
                      uint8_t esc_max, uint16_t fg, uint16_t bg)
{
    uint8_t esc = limitar_escala(esc_max);
    linha_t L[MAX_LINHAS];
    int n;

    TRAVAR();
    for (;;) {
        int max_chars = (w - 2 * MARGEM + esc) / (CELULA_L * esc);
        if (max_chars < 1) max_chars = 1;
        n = quebrar(texto, max_chars, L, MAX_LINHAS);
        if ((n <= MAX_LINHAS && altura_linhas(n, esc) <= h) || esc == 1) break;
        esc--;
    }
    if (n > MAX_LINHAS) n = MAX_LINHAS;
    while (n > 1 && altura_linhas(n, esc) > h) n--;   /* ultimo recurso: corta linhas */

    int altura = altura_linhas(n, esc);
    display_retangulo(x, y, w, h, bg);

    int y0 = y + (h - altura) / 2;
    if (y0 < y) y0 = y;
    for (int i = 0; i < n; i++) {
        int larg = contar_glifos(L[i].ini, L[i].bytes) * CELULA_L * esc - esc;
        int xt = x + (w - larg) / 2;
        if (xt < x) xt = x;
        desenhar_trecho(xt, y0 + i * PASSO_LINHA * esc, L[i].ini, L[i].bytes, esc, fg, bg);
    }
    DESTRAVAR();
    return altura;
}

/* ---------------------------- Imagem RGB565 vinda de arquivo ---------------------------- */
esp_err_t display_imagem_arquivo(int x, int y, int w, int h, const char *caminho)
{
    if (x < 0 || y < 0 || w <= 0 || h <= 0 || x + w > DISP_W || y + h > DISP_H) {
        return ESP_ERR_INVALID_ARG;
    }

    FILE *f = fopen(caminho, "rb");
    if (!f) {
        ESP_LOGW(TAG, "nao consegui abrir %s", caminho);
        return ESP_ERR_NOT_FOUND;
    }

    fseek(f, 0, SEEK_END);
    long tam = ftell(f);
    fseek(f, 0, SEEK_SET);
    const size_t esperado = (size_t)w * (size_t)h * 2;
    if (tam != (long)esperado) {
        ESP_LOGW(TAG, "%s: tamanho %ld, esperado %u (%dx%d RGB565)", caminho, tam, (unsigned)esperado, w, h);
        fclose(f);
        return ESP_ERR_INVALID_SIZE;
    }

    TRAVAR();
    set_janela(x, y, x + w - 1, y + h - 1);
    size_t restante = esperado;
    esp_err_t ret = ESP_OK;
    while (restante) {
        size_t n = restante < MAX_CHUNK ? restante : MAX_CHUNK;
        size_t lido = fread(s_buf, 1, n, f);
        if (lido == 0 || (lido & 1)) { ret = ESP_FAIL; break; }
#if IMG_TROCAR_BYTES
        for (size_t i = 0; i < lido / 2; i++) s_buf[i] = sw(s_buf[i]);
#endif
        lcd_data(s_buf, lido);
        restante -= lido;
    }
    DESTRAVAR();
    fclose(f);
    if (ret != ESP_OK) ESP_LOGW(TAG, "leitura interrompida em %s", caminho);
    return ret;
}
