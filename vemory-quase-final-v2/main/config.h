#pragma once

/* Botao de Confirmacao (GPIO 34: input-only com pull-up externo 10k) */
#define PIN_BTN_CONFIRMA 34

/* Toque resistivo (desabilitado por padrao para nao conflitar com o LCD paralelo 8-bit) */
#define TOQUE_HABILITADO 0
#define TOQUE_XP 35
#define TOQUE_XM 39
#define TOQUE_YP 36
#define TOQUE_YM 35
#define TOQUE_LIMIAR_ADC 250

/* LED RGB */
#define PIN_LED_R 32
#define PIN_LED_G 33
#define LED_ANODO_COMUM 0

/* Som reservado para uso futuro */
#define SOM_ACERTO    0
#define SOM_INCENTIVO 1

/* Cartao SD externo (SPI2_HOST independente do LCD paralelo) */
#define SD_SPI_HOST  SPI2_HOST
#define PIN_SD_SCK   18
#define PIN_SD_MISO  19
#define PIN_SD_MOSI  23
#define PIN_SD_CS    5
#define SD_MONTAGEM  "/sdcard"

/* Wi-Fi Access Point */
#define WIFI_SSID  "Vemory"
#define WIFI_SENHA "vemory123"
#define WIFI_IP    "192.168.4.1"

/* Jogo */
#define TEMPO_FEEDBACK_MS 2500
#define TESTE_NO_BOOT     1
