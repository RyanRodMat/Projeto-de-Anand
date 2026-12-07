#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

#define MAX_FAMILIARES 32
#define MAX_PERGUNTAS  32
#define MAX_OPCOES     4
#define TAM_NOME       32
#define TAM_TEXTO      96
#define FOTO_BYTES     (200 * 200 * 2)

typedef struct {
    int  id;
    char nome[TAM_NOME];
} familiar_t;

typedef struct {
    int  id;
    char texto[TAM_TEXTO];
    int  correto;
    int  opcoes[MAX_OPCOES];
    int  n_opcoes;
} pergunta_t;

void dados_init(void);
int  dados_total_familiares(void);
bool dados_get_familiar(int idx, familiar_t *out);
bool dados_buscar_familiar_id(int id, familiar_t *out);
void dados_caminho_foto(int id, char *out, size_t tam);

int  dados_total_perguntas(void);
bool dados_get_pergunta(int idx, pergunta_t *out);

esp_err_t dados_adicionar_familiar(const char *nome, const uint8_t *rgb565, size_t tam, int *id_out);
esp_err_t dados_remover_familiar(int id);
esp_err_t dados_adicionar_pergunta(const char *texto, int correto, const int *opcoes, int n_opcoes, int *id_out);
esp_err_t dados_remover_pergunta(int id);
