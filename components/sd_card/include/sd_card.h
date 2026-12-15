#include "driver/sdspi_host.h"
#include "sdmmc_cmd.h"
#include "esp_vfs_fat.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include <dirent.h>

#define CS_PIN_SD 10
#define MOSI_PIN_SD 11
#define CLK_PIN_SD 12
#define MISO_PIN_SD 13
#define MOUNT_POINT "/sdcard"
#define SD_HOST SPI2_HOST

static const char *SD_TAG;

void sd_init(void);
uint8_t *sd_read_rom(size_t* out_size);
