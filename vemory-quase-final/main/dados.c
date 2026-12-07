#include "dados.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "esp_log.h"
#include "config.h"

static const char *TAG = "dados";

#define ARQ_FAMILIARES SD_MONTAGEM "/familia.txt"
#define ARQ_PERGUNTAS  SD_MONTAGEM "/pergunt.txt"

static familiar_t s_fams[MAX_FAMILIARES];
static int s_nfams = 0;
static pergunta_t s_pergs[MAX_PERGUNTAS];
static int s_npergs = 0;

static void tirar_enter(char *s)
{
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r')) s[--n] = '\0';
}

static void salvar_familiares(void)
{
    FILE *f = fopen(ARQ_FAMILIARES, "w");
    if (!f) return;
    for (int i = 0; i < s_nfams; i++) {
        fprintf(f, "%d|%s\n", s_fams[i].id, s_fams[i].nome);
    }
    fclose(f);
}

static void salvar_perguntas(void)
{
    FILE *f = fopen(ARQ_PERGUNTAS, "w");
    if (!f) return;
    for (int i = 0; i < s_npergs; i++) {
        fprintf(f, "%d|%s|%d|", s_pergs[i].id, s_pergs[i].texto, s_pergs[i].correto);
        for (int j = 0; j < s_pergs[i].n_opcoes; j++) {
            fprintf(f, "%s%d", j > 0 ? "," : "", s_pergs[i].opcoes[j]);
        }
        fprintf(f, "\n");
    }
    fclose(f);
}

void dados_init(void)
{
    s_nfams = 0;
    s_npergs = 0;

    FILE *f = fopen(ARQ_FAMILIARES, "r");
    if (f) {
        char linha[128];
        while (fgets(linha, sizeof(linha), f) && s_nfams < MAX_FAMILIARES) {
            tirar_enter(linha);
            char *sep = strchr(linha, '|');
            if (!sep) continue;
            *sep = '\0';
            s_fams[s_nfams].id = atoi(linha);
            snprintf(s_fams[s_nfams].nome, TAM_NOME, "%s", sep + 1);
            if (s_fams[s_nfams].id > 0) s_nfams++;
        }
        fclose(f);
    }

    f = fopen(ARQ_PERGUNTAS, "r");
    if (f) {
        char linha[256];
        while (fgets(linha, sizeof(linha), f) && s_npergs < MAX_PERGUNTAS) {
            tirar_enter(linha);
            char *p1 = strchr(linha, '|'); if (!p1) continue; *p1++ = '\0';
            char *p2 = strchr(p1, '|');    if (!p2) continue; *p2++ = '\0';
            char *p3 = strchr(p2, '|');    if (!p3) continue; *p3++ = '\0';

            pergunta_t p = {0};
            p.id = atoi(linha);
            snprintf(p.texto, TAM_TEXTO, "%s", p1);
            p.correto = atoi(p2);

            char *tok = strtok(p3, ",");
            while (tok && p.n_opcoes < MAX_OPCOES) {
                int v = atoi(tok);
                if (v > 0) p.opcoes[p.n_opcoes++] = v;
                tok = strtok(NULL, ",");
            }
            if (p.id > 0 && p.n_opcoes >= 2) s_pergs[s_npergs++] = p;
        }
        fclose(f);
    }
    ESP_LOGI(TAG, "Carregados %d familiares e %d perguntas", s_nfams, s_npergs);
}

int  dados_total_familiares(void) { return s_nfams; }
int  dados_total_perguntas(void)  { return s_npergs; }

bool dados_get_familiar(int idx, familiar_t *out)
{
    if (idx < 0 || idx >= s_nfams) return false;
    *out = s_fams[idx];
    return true;
}

bool dados_buscar_familiar_id(int id, familiar_t *out)
{
    for (int i = 0; i < s_nfams; i++) {
        if (s_fams[i].id == id) { *out = s_fams[i]; return true; }
    }
    return false;
}

void dados_caminho_foto(int id, char *out, size_t tam)
{
    snprintf(out, tam, "%s/f%d.rgb", SD_MONTAGEM, id);
}

bool dados_get_pergunta(int idx, pergunta_t *out)
{
    if (idx < 0 || idx >= s_npergs) return false;
    *out = s_pergs[idx];
    return true;
}

esp_err_t dados_adicionar_familiar(const char *nome, const uint8_t *rgb565, size_t tam, int *id_out)
{
    if (!nome || !nome[0] || !rgb565 || tam != FOTO_BYTES || s_nfams >= MAX_FAMILIARES) {
        return ESP_ERR_INVALID_ARG;
    }
    int novo_id = (s_nfams > 0) ? s_fams[s_nfams - 1].id + 1 : 1;

    char path[64];
    dados_caminho_foto(novo_id, path, sizeof(path));
    FILE *f = fopen(path, "wb");
    if (!f) return ESP_FAIL;
    size_t ok = fwrite(rgb565, 1, tam, f);
    fclose(f);
    if (ok != tam) { unlink(path); return ESP_FAIL; }

    s_fams[s_nfams].id = novo_id;
    snprintf(s_fams[s_nfams].nome, TAM_NOME, "%s", nome);
    s_nfams++;
    salvar_familiares();
    if (id_out) *id_out = novo_id;
    return ESP_OK;
}

esp_err_t dados_remover_familiar(int id)
{
    for (int i = 0; i < s_nfams; i++) {
        if (s_fams[i].id == id) {
            for (int j = i; j + 1 < s_nfams; j++) s_fams[j] = s_fams[j + 1];
            s_nfams--;
            salvar_familiares();
            char path[64];
            dados_caminho_foto(id, path, sizeof(path));
            unlink(path);
            return ESP_OK;
        }
    }
    return ESP_ERR_NOT_FOUND;
}

esp_err_t dados_adicionar_pergunta(const char *texto, int correto, const int *opcoes, int n_opcoes, int *id_out)
{
    if (!texto || !texto[0] || n_opcoes < 2 || n_opcoes > MAX_OPCOES || s_npergs >= MAX_PERGUNTAS) {
        return ESP_ERR_INVALID_ARG;
    }
    int novo_id = (s_npergs > 0) ? s_pergs[s_npergs - 1].id + 1 : 1;

    pergunta_t p = {0};
    p.id = novo_id;
    snprintf(p.texto, TAM_TEXTO, "%s", texto);
    p.correto = correto;
    p.n_opcoes = n_opcoes;
    memcpy(p.opcoes, opcoes, n_opcoes * sizeof(int));

    s_pergs[s_npergs++] = p;
    salvar_perguntas();
    if (id_out) *id_out = novo_id;
    return ESP_OK;
}

esp_err_t dados_remover_pergunta(int id)
{
    for (int i = 0; i < s_npergs; i++) {
        if (s_pergs[i].id == id) {
            for (int j = i; j + 1 < s_npergs; j++) s_pergs[j] = s_pergs[j + 1];
            s_npergs--;
            salvar_perguntas();
            return ESP_OK;
        }
    }
    return ESP_ERR_NOT_FOUND;
}
