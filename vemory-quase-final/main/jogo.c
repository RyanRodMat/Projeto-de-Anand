#include "jogo.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "botoes.h"
#include "config.h"
#include "dados.h"
#include "leds.h"
#include "som.h"
#include "telas.h"

void jogo_tarefa(void *arg)
{
    (void)arg;
    tela_boas_vindas();
    botao_esperar_clique();

    int idx_perg = 0;

    for (;;) {
        int total = dados_total_perguntas();
        if (total <= 0) {
            tela_sem_perguntas();
            botao_esperar_clique();
            continue;
        }

        if (idx_perg >= total) idx_perg = 0;
        pergunta_t p;
        dados_get_pergunta(idx_perg, &p);

        int idx_opc = 0;
        for (;;) {
            int fam_id = p.opcoes[idx_opc];
            familiar_t f = {0};
            dados_buscar_familiar_id(fam_id, &f);

            char foto[64];
            dados_caminho_foto(fam_id, foto, sizeof(foto));
            tela_foto_opcoes(p.texto, foto, f.nome[0] ? f.nome : "Familiar");

            bool confirmou = false;
            for (int t = 0; t < 150; t++) {
                if (botao_confirmar_pressionado()) {
                    while (botao_confirmar_pressionado()) vTaskDelay(pdMS_TO_TICKS(20));
                    confirmou = true;
                    break;
                }
                vTaskDelay(pdMS_TO_TICKS(20));
            }

            if (!confirmou) {
                idx_opc = (idx_opc + 1) % p.n_opcoes;
                continue;
            }

            if (p.opcoes[idx_opc] == p.correto) {
                led_verde();
                som_tocar(SOM_ACERTO);
                tela_confirmacao(true);
                vTaskDelay(pdMS_TO_TICKS(TEMPO_FEEDBACK_MS));
                leds_apagar();
                idx_perg = (idx_perg + 1) % total;
                break;
            } else {
                led_amarelo();
                som_tocar(SOM_INCENTIVO);
                tela_confirmacao(false);
                vTaskDelay(pdMS_TO_TICKS(TEMPO_FEEDBACK_MS));
                leds_apagar();
            }
        }
    }
}
