/*
 * Vemory - Telas da interface
 * Layout em pe (240x320), alto contraste, fontes grandes.
 */
#include "telas.h"

#include <math.h>

#include "display.h"

/* ---------------------------- Paleta ---------------------------- */
#define COR_FUNDO     RGB565(10, 25, 70)     /* azul bem escuro          */
#define COR_FAIXA     RGB565(25, 60, 140)    /* faixa da pergunta        */
#define COR_TEXTO     COR_BRANCO
#define COR_DESTAQUE  RGB565(255, 210, 0)    /* amarelo                  */
#define COR_CINZA     RGB565(90, 90, 90)
#define COR_ACERTO    RGB565(0, 110, 45)     /* verde escuro             */
#define COR_INCENTIVO RGB565(255, 190, 0)    /* amarelo/ambar            */
#define COR_ESCURO    RGB565(30, 30, 30)

/* ---------------------------- Layout da tela foto + pergunta ----------------------------
 *   y =   0..59   pergunta (ate 2 linhas, escala 2)
 *   y =  62..261  foto 200x200 centralizada (x = 20..219)
 *   y = 262..319  nome do familiar (escala 3)
 */
#define FAIXA_PERGUNTA_H 60
#define FOTO_X ((DISP_W - FOTO_LADO) / 2)
#define FOTO_Y 62

void tela_boas_vindas(void)
{
    display_preencher(COR_FUNDO);
    display_paragrafo(0, 40, DISP_W, 80, "Vemory", 6, COR_DESTAQUE, COR_FUNDO);
    display_retangulo(60, 128, 120, 4, COR_DESTAQUE);
    display_paragrafo(0, 145, DISP_W, 80, "Jogo da memória", 3, COR_TEXTO, COR_FUNDO);
    display_paragrafo(0, 240, DISP_W, 70, "Aperte um botão para começar", 2, COR_DESTAQUE, COR_FUNDO);
}

esp_err_t tela_foto_opcoes(const char *caminho_foto, const char *nome, const char *pergunta)
{
    /* Pergunta */
    display_paragrafo(0, 0, DISP_W, FAIXA_PERGUNTA_H, pergunta, 2, COR_TEXTO, COR_FAIXA);

    /* Moldura ao redor da foto (nao pinta a area da foto: evita piscar) */
    display_retangulo(0, FAIXA_PERGUNTA_H, DISP_W, FOTO_Y - FAIXA_PERGUNTA_H, COR_FUNDO);
    display_retangulo(0, FOTO_Y, FOTO_X, FOTO_LADO, COR_FUNDO);
    display_retangulo(FOTO_X + FOTO_LADO, FOTO_Y, DISP_W - FOTO_X - FOTO_LADO, FOTO_LADO, COR_FUNDO);

    /* Foto */
    esp_err_t r = display_imagem_arquivo(FOTO_X, FOTO_Y, FOTO_LADO, FOTO_LADO, caminho_foto);
    if (r != ESP_OK) {
        display_retangulo(FOTO_X, FOTO_Y, FOTO_LADO, FOTO_LADO, COR_CINZA);
        display_paragrafo(FOTO_X, FOTO_Y + 70, FOTO_LADO, 60, "Sem foto", 3, COR_TEXTO, COR_CINZA);
    }

    /* Nome do familiar */
    int y_nome = FOTO_Y + FOTO_LADO;
    display_paragrafo(0, y_nome, DISP_W, DISP_H - y_nome, nome, 3, COR_DESTAQUE, COR_FUNDO);
    return r;
}

void tela_confirmacao(bool acertou)
{
    if (acertou) {
        display_preencher(COR_ACERTO);
        display_circulo(120, 95, 75, COR_BRANCO);
        display_linha(85, 95, 110, 122, 14, COR_ACERTO);    /* check */
        display_linha(110, 122, 160, 65, 14, COR_ACERTO);
        display_paragrafo(0, 182, DISP_W, 60, "Parabéns!", 4, COR_TEXTO, COR_ACERTO);
        display_paragrafo(0, 246, DISP_W, 72, "Você acertou!", 3, COR_TEXTO, COR_ACERTO);
    } else {
        /* Mensagem de incentivo: sem X, sem vermelho, sem tom negativo. */
        display_preencher(COR_INCENTIVO);
        display_circulo(120, 95, 75, COR_ESCURO);
        display_circulo(96, 78, 9, COR_INCENTIVO);           /* olhos */
        display_circulo(144, 78, 9, COR_INCENTIVO);
        int px = 0, py = 0;                                  /* sorriso */
        for (int k = 0; k <= 8; k++) {
            float ang = (30.0f + 15.0f * k) * 3.14159265f / 180.0f;
            int x = 120 + (int)(38.0f * cosf(ang));
            int y = 100 + (int)(38.0f * sinf(ang));
            if (k > 0) display_linha(px, py, x, y, 8, COR_INCENTIVO);
            px = x;
            py = y;
        }
        display_paragrafo(0, 182, DISP_W, 60, "Quase lá!", 4, COR_ESCURO, COR_INCENTIVO);
        display_paragrafo(0, 246, DISP_W, 72, "Vamos tentar de novo", 3, COR_ESCURO, COR_INCENTIVO);
    }
}
