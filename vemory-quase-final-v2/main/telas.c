#include "telas.h"
#include "display.h"

#define COR_FUNDO    RGB565(18, 38, 78)
#define COR_FAIXA    RGB565(34, 96, 168)
#define COR_DESTAQUE RGB565(250, 204, 21)
#define COR_ACERTO   RGB565(22, 163, 74)
#define COR_TENTAR   RGB565(217, 119, 6)

void tela_boas_vindas(void)
{
    display_preencher(COR_FUNDO);
    display_paragrafo(10, 45, 220, 60, "Vemory", 5, COR_DESTAQUE, COR_FUNDO);
    display_retangulo(30, 112, 180, 4, COR_DESTAQUE);
    display_paragrafo(10, 135, 220, 45, "Jogo da memoria", 2, COR_BRANCO, COR_FUNDO);
    display_paragrafo(10, 210, 220, 60, "Aperte Confirma para comecar", 2, COR_DESTAQUE, COR_FUNDO);
}

void tela_sem_perguntas(void)
{
    display_preencher(COR_FUNDO);
    display_paragrafo(10, 40, 220, 50, "Sem perguntas", 3, COR_DESTAQUE, COR_FUNDO);
    display_paragrafo(10, 110, 220, 80, "Conecte no Wi-Fi Vemory e acesse 192.168.4.1", 2, COR_BRANCO, COR_FUNDO);
    display_paragrafo(10, 220, 220, 50, "Depois aperte Confirma", 2, COR_DESTAQUE, COR_FUNDO);
}

void tela_erro(const char *msg)
{
    uint16_t vermelho = RGB565(153, 27, 27);
    display_preencher(vermelho);
    display_paragrafo(10, 70, 220, 40, "Atencao", 3, COR_DESTAQUE, vermelho);
    display_paragrafo(10, 130, 220, 100, msg, 2, COR_BRANCO, vermelho);
}

void tela_foto_opcoes(const char *pergunta, const char *caminho_foto, const char *nome_opcao)
{
    display_preencher(COR_FUNDO);
    display_paragrafo(0, 0, 240, 54, pergunta, 2, COR_BRANCO, COR_FAIXA);

    if (display_imagem_arquivo(20, 60, 200, 200, caminho_foto) != ESP_OK) {
        uint16_t azul_caixa = RGB565(30, 58, 95);
        display_retangulo(20, 60, 200, 200, azul_caixa);
        display_paragrafo(25, 130, 190, 50, "Sem foto", 2, COR_BRANCO, azul_caixa);
    }

    display_paragrafo(6, 266, 228, 50, nome_opcao, 3, COR_DESTAQUE, COR_FUNDO);
}

void tela_confirmacao(bool acertou)
{
    if (acertou) {
        display_preencher(COR_ACERTO);
        display_linha(72, 125, 105, 160, 10, COR_BRANCO);
        display_linha(105, 160, 172, 85, 10, COR_BRANCO);
        display_paragrafo(10, 185, 220, 45, "Parabens!", 3, COR_BRANCO, COR_ACERTO);
        display_paragrafo(10, 235, 220, 40, "Voce acertou!", 2, COR_BRANCO, COR_ACERTO);
    } else {
        display_preencher(COR_TENTAR);
        display_circulo(120, 115, 42, COR_BRANCO);
        display_circulo(120, 115, 34, COR_TENTAR);
        display_circulo(106, 105, 5, COR_BRANCO);
        display_circulo(134, 105, 5, COR_BRANCO);
        display_linha(102, 128, 120, 138, 5, COR_BRANCO);
        display_linha(120, 138, 138, 128, 5, COR_BRANCO);
        display_paragrafo(10, 180, 220, 45, "Quase la!", 3, COR_BRANCO, COR_TENTAR);
        display_paragrafo(10, 230, 220, 45, "Tente de novo!", 2, COR_BRANCO, COR_TENTAR);
    }
}
