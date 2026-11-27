
#ifndef NAIEMILI_JOGO_H
#define NAIEMILI_JOGO_H

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    const char *caminho_foto;
    const char *nome;
    const char *pergunta;
    bool resposta_correta;
} NaiemiliOpcao;

typedef struct {
    const NaiemiliOpcao *opcoes;
    size_t quantidade_opcoes;
} NaiemiliQuestao;

void naiemili_jogo_iniciar(
    const NaiemiliQuestao *questoes,
    size_t quantidade_questoes
);

#endif
