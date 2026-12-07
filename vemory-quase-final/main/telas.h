#pragma once
#include <stdbool.h>

void tela_boas_vindas(void);
void tela_sem_perguntas(void);
void tela_erro(const char *msg);
void tela_foto_opcoes(const char *pergunta, const char *caminho_foto, const char *nome_opcao);
void tela_confirmacao(bool acertou);
