#include "sdcard.h"

#include "driver/sdspi_host.h"
#include "driver/spi_common.h"
#include "esp_log.h"
#include "esp_vfs_fat.h"

#include "config.h"

static const char *TAG = "sd";

esp_err_t sd_init(void)
{
    spi_bus_config_t bus = {
        .mosi_io_num = PIN_SD_MOSI,
        .miso_io_num = PIN_SD_MISO,
        .sclk_io_num = PIN_SD_SCK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
    };
    esp_err_t r = spi_bus_initialize(SD_SPI_HOST, &bus, SPI_DMA_CH_AUTO);
    if (r != ESP_OK) return r;

    esp_vfs_fat_sdmmc_mount_config_t mc = { .max_files = 5 };
    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = SD_SPI_HOST;

    sdspi_device_config_t slot = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot.gpio_cs = PIN_SD_CS;
    slot.host_id = SD_SPI_HOST;

    sdmmc_card_t *card = NULL;
    r = esp_vfs_fat_sdspi_mount(SD_MONTAGEM, &host, &slot, &mc, &card);
    if (r == ESP_OK) ESP_LOGI(TAG, "Cartao SD montado");
    return r;
}
