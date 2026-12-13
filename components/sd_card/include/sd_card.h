#include "driver/sdspi_host.h"
#include "sdmmc_cmd.h"
#include "esp_vfs_fat.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include <dirent.h>

#define CS_PIN_SD 15
#define MOSI_PIN_SD 16
#define CLK_PIN_SD 17
#define MISO_PIN_SD 18
#define MOUNT_POINT "/sdcard"

static const char *SD_TAG;

void sd_init(void);
void mount_sd_reader(void);
uint8_t *sd_read_rom(size_t* out_size);
