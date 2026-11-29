#ifndef NAIEMILI_JOGO_H
#define NAIEMILI_JOGO_H
#include <stdbool.h>
#include <stddef.h>

typedef struct {
const char *foto;
const char *nome;
const char *pergunta;
bool correta; }
Opcao;

typedef struct {
const Opcao *opcoes;
size_t quantidade;
} Pergunta;

void naie_jogo_iniciar(
const Pergunta *perguntas,
size_t quantidade_perguntas
); 
#endif
