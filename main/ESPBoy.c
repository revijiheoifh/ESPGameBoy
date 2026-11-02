#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "tft_init.h"
#include "peanut_gb.h"
#include "sd_card.h"

void app_main(void)
{
  esp_lcd_panel_io_handle_t io_handle = NULL;
  esp_lcd_panel_handle_t panel_handle = NULL;
  ESP_ERROR_CHECK(tft_init(&io_handle, &panel_handle));
  sd_init();  
  size_t rom_size;
  uint8_t *rom_data = sd_read_rom(&rom_size);
  if (!rom_data) return;
}
