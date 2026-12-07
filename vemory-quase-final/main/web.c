#include "web.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"

#include "config.h"
#include "dados.h"

static const char *TAG = "web";

extern const uint8_t index_html_start[] asm("_binary_index_html_start");
extern const uint8_t index_html_end[]   asm("_binary_index_html_end");

static esp_err_t h_index(httpd_req_t *req)
{
    size_t tam = (size_t)(index_html_end - index_html_start);
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    return httpd_resp_send(req, (const char *)index_html_start, (ssize_t)tam);
}

static esp_err_t h_get_dados(httpd_req_t *req)
{
    char *buf = malloc(4096);
    if (!buf) return httpd_resp_send_500(req);

    int pos = snprintf(buf, 4096, "{\"familiares\":[");
    int nf = dados_total_familiares();
    for (int i = 0; i < nf; i++) {
        familiar_t f;
        if (!dados_get_familiar(i, &f)) continue;
        pos += snprintf(buf + pos, 4096 - pos, "%s{\"id\":%d,\"nome\":\"%s\"}",
                        i > 0 ? "," : "", f.id, f.nome);
    }
    pos += snprintf(buf + pos, 4096 - pos, "],\"perguntas\":[");
    int np = dados_total_perguntas();
    for (int i = 0; i < np; i++) {
        pergunta_t p;
        if (!dados_get_pergunta(i, &p)) continue;
        pos += snprintf(buf + pos, 4096 - pos, "%s{\"id\":%d,\"texto\":\"%s\",\"correto\":%d,\"opcoes\":[",
                        i > 0 ? "," : "", p.id, p.texto, p.correto);
        for (int j = 0; j < p.n_opcoes; j++) {
            pos += snprintf(buf + pos, 4096 - pos, "%s%d", j > 0 ? "," : "", p.opcoes[j]);
        }
        pos += snprintf(buf + pos, 4096 - pos, "]}");
    }
    snprintf(buf + pos, 4096 - pos, "]}");

    httpd_resp_set_type(req, "application/json; charset=utf-8");
    esp_err_t r = httpd_resp_sendstr(req, buf);
    free(buf);
    return r;
}

static esp_err_t h_post_familiar(httpd_req_t *req)
{
    const size_t esperado = 64 + FOTO_BYTES;
    if (req->content_len != esperado) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Tamanho invalido");
    }

    uint8_t *buf = malloc(esperado);
    if (!buf) return httpd_resp_send_500(req);

    size_t recebido = 0;
    while (recebido < esperado) {
        int n = httpd_req_recv(req, (char *)buf + recebido, esperado - recebido);
        if (n <= 0) {
            if (n == HTTPD_SOCK_ERR_TIMEOUT) continue;
            free(buf);
            return httpd_resp_send_500(req);
        }
        recebido += (size_t)n;
    }

    char nome[TAM_NOME] = {0};
    memcpy(nome, buf, TAM_NOME - 1);

    int id = 0;
    esp_err_t r = dados_adicionar_familiar(nome, buf + 64, FOTO_BYTES, &id);
    free(buf);

    if (r != ESP_OK) return httpd_resp_send_500(req);
    return httpd_resp_sendstr(req, "ok");
}

static esp_err_t h_post_pergunta(httpd_req_t *req)
{
    char buf[256] = {0};
    if (req->content_len <= 0 || req->content_len >= sizeof(buf)) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Corpo invalido");
    }
    if (httpd_req_recv(req, buf, req->content_len) <= 0) return httpd_resp_send_500(req);

    char *p1 = strchr(buf, '|'); if (!p1) return httpd_resp_send_400(req); *p1++ = '\0';
    char *p2 = strchr(p1, '|');  if (!p2) return httpd_resp_send_400(req); *p2++ = '\0';

    int correto = atoi(p1);
    int opcoes[MAX_OPCOES] = {0};
    int n_opcoes = 0;
    char *tok = strtok(p2, ",");
    while (tok && n_opcoes < MAX_OPCOES) {
        int v = atoi(tok);
        if (v > 0) opcoes[n_opcoes++] = v;
        tok = strtok(NULL, ",");
    }

    if (dados_adicionar_pergunta(buf, correto, opcoes, n_opcoes, NULL) != ESP_OK) {
        return httpd_resp_send_400(req);
    }
    return httpd_resp_sendstr(req, "ok");
}

static esp_err_t h_post_apagar(httpd_req_t *req)
{
    char buf[64] = {0};
    if (req->content_len <= 0 || req->content_len >= sizeof(buf)) return httpd_resp_send_400(req);
    if (httpd_req_recv(req, buf, req->content_len) <= 0) return httpd_resp_send_500(req);

    char *sep = strchr(buf, '|');
    if (!sep) return httpd_resp_send_400(req);
    *sep++ = '\0';
    int id = atoi(sep);

    esp_err_t r = (strcmp(buf, "familiar") == 0) ? dados_remover_familiar(id) : dados_remover_pergunta(id);
    if (r != ESP_OK) return httpd_resp_send_404(req);
    return httpd_resp_sendstr(req, "ok");
}

esp_err_t web_iniciar(void)
{
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_ap();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    wifi_config_t ap = {
        .ap = {
            .ssid = WIFI_SSID,
            .ssid_len = strlen(WIFI_SSID),
            .password = WIFI_SENHA,
            .max_connection = 4,
            .authmode = WIFI_AUTH_WPA_WPA2_PSK,
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &ap));
    ESP_ERROR_CHECK(esp_wifi_start());

    httpd_config_t hcfg = HTTPD_DEFAULT_CONFIG();
    hcfg.stack_size = 8192;
    httpd_handle_t srv = NULL;
    ESP_ERROR_CHECK(httpd_start(&srv, &hcfg));

    httpd_uri_t rotas[] = {
        { .uri = "/",             .method = HTTP_GET,  .handler = h_index },
        { .uri = "/api/dados",    .method = HTTP_GET,  .handler = h_get_dados },
        { .uri = "/api/familiar", .method = HTTP_POST, .handler = h_post_familiar },
        { .uri = "/api/pergunta", .method = HTTP_POST, .handler = h_post_pergunta },
        { .uri = "/api/apagar",   .method = HTTP_POST, .handler = h_post_apagar },
    };
    for (int i = 0; i < 5; i++) httpd_register_uri_handler(srv, &rotas[i]);

    ESP_LOGI(TAG, "Wi-Fi '%s' ativo em http://%s", WIFI_SSID, WIFI_IP);
    return ESP_OK;
}
