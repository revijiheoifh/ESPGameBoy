#include <stdio.h>
#include <string.h>
#include <dirent.h>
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
#include "esp_vfs_fat.h"

#define CS_PIN_SD 15
#define MOSI_PIN_SD 16
#define CLK_PIN_SD 17
#define MISO_PIN_SD 18
#define MOUNT_POINT "/sdcard"

static const char *TAG = "sd";

void sd_init(void)
{
    spi_bus_config_t bus_cfg = {
        .mosi_io_num = MOSI_PIN_SD,
        .miso_io_num = MISO_PIN_SD,
        .sclk_io_num = CLK_PIN_SD,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4000,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(SPI3_HOST, &bus_cfg, SDSPI_DEFAULT_DMA));

    sdspi_device_config_t dev_cfg = SDSPI_DEVICE_CONFIG_DEFAULT();
    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    dev_cfg.host_id = SPI3_HOST;
    dev_cfg.gpio_cs = CS_PIN_SD;

    esp_vfs_fat_sdmmc_mount_config_t mount_cfg = {
      .format_if_mount_failed = false,
      .max_files = 5,
      .allocation_unit_size = 16 * 1024,
    };

    sdmmc_card_t *card;
    const char mount_point[] = MOUNT_POINT;
    ESP_LOGI(TAG, "SD card Init");

    ESP_LOGI(TAG, "Mounting filesystem");
    ESP_ERROR_CHECK(esp_vfs_fat_sdspi_mount(mount_point, &host, &dev_cfg, &mount_cfg, &card));

    ESP_LOGI(TAG, "Filesystem mounted");

    sdmmc_card_print_info(stdout, card);
}

uint8_t *sd_read_rom(size_t *out_size)
{
    char path[300];
    bool found = false;

    DIR *d = opendir(MOUNT_POINT);
    if (!d) {
        ESP_LOGE(TAG, "Could not open card directory");
        return NULL;
    }
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        if (e->d_name[0] == '.') continue;
        const char *ext = strrchr(e->d_name, '.');
        if (ext && (strcasecmp(ext, ".gb") == 0 || strcasecmp(ext, ".gbc") == 0)) {
            snprintf(path, sizeof(path), "%s/%s", MOUNT_POINT, e->d_name);
            found = true;
            break;
        }
    }
    closedir(d);
    if (!found) {
        ESP_LOGE(TAG, "No ROM found on card");
        return NULL;
    }

    FILE *f = fopen(path, "rb");
    if (!f) {
        ESP_LOGE(TAG, "Could not open %s", path);
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    size_t size = ftell(f);
    fseek(f, 0, SEEK_SET);

    uint8_t *buf = heap_caps_malloc(size, MALLOC_CAP_SPIRAM);
    if (!buf) {
        ESP_LOGE(TAG, "Not enough PSRAM for %u bytes", (unsigned)size);
        fclose(f);
        return NULL;
    }
    size_t got = fread(buf, 1, size, f);
    fclose(f);
    if (got != size) {
        ESP_LOGE(TAG, "Short read: %u of %u", (unsigned)got, (unsigned)size);
        free(buf);
        return NULL;
    }

    ESP_LOGI(TAG, "Loaded %s (%u bytes)", path, (unsigned)size);
    *out_size = size;
    return buf;
}

void app_main(void)
{
  esp_lcd_panel_io_handle_t io_handle = NULL;
  esp_lcd_panel_handle_t panel_handle = NULL;
  ESP_ERROR_CHECK(tft_init(&io_handle, &panel_handle));
  sd_init();  
  size_t rom_size;
  uint8_t *rom_data = sd_read_rom(&rom_size);
  if (!rom_data) return;

  ESP_LOGI(TAG, "First bytes: %02X %02X %02X %02X", rom_data[0], rom_data[1], rom_data[2], rom_data[3]);
}
