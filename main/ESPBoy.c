#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "esp_lcd_panel_ops.h"
#include "tft_init.h"
#include "peanut_gb.h"
#include "driver/sdspi_host.h"
#include "sdmmc_cmd.h"

#define CS_PIN_SD 15
#define MOSI_PIN_SD 16
#define CLK_PIN_SD 17
#define MISO_PIN_SD 18

static const char *TAG = "sd";

void sd_init(void)
{
    // 1. SPI bus (once, even if shared)
    spi_bus_config_t bus_cfg = {
        .mosi_io_num = MOSI_PIN_SD,
        .miso_io_num = MISO_PIN_SD,
        .sclk_io_num = CLK_PIN_SD,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4000,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(SPI3_HOST, &bus_cfg, SDSPI_DEFAULT_DMA));

    // 2. Init the SD SPI driver
    ESP_ERROR_CHECK(sdspi_host_init());

    // 3. Attach the card as a device on the bus
    sdspi_device_config_t dev_cfg = SDSPI_DEVICE_CONFIG_DEFAULT();
    dev_cfg.host_id = SPI3_HOST;
    dev_cfg.gpio_cs = CS_PIN_SD;
    // dev_cfg.gpio_cd / gpio_wp default to "not used" via SDSPI_SLOT_NO_CD / NO_WP

    sdspi_dev_handle_t handle;
    ESP_ERROR_CHECK(sdspi_host_init_device(&dev_cfg, &handle));

    // 4. Host struct for the upper SD/MMC layer; slot = the device handle
    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = handle;

    // 5. Probe and initialize the card
    sdmmc_card_t *card = malloc(sizeof(sdmmc_card_t));
    esp_err_t ret = sdmmc_card_init(&host, card);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Card init failed: %s", esp_err_to_name(ret));
        return;
    }
    sdmmc_card_print_info(stdout, card);

    // Raw sector access works now, e.g. sdmmc_read_sectors() / sdmmc_write_sectors()
}

void app_main(void)
{
  esp_lcd_panel_io_handle_t io_handle = NULL;
  esp_lcd_panel_handle_t panel_handle = NULL;
  ESP_ERROR_CHECK(tft_init(&io_handle, &panel_handle));
  sd_init();
}
