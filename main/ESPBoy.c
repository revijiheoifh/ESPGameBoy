#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include "tft_init.h"
#include "sd_card.h"
#include "game_handling.h"

esp_lcd_panel_io_handle_t io_handle = NULL;
esp_lcd_panel_handle_t panel_handle = NULL;

void app_main(void)
{
  sd_init();
  button_init();
  size_t rom_size;
  uint8_t *rom_data = sd_read_rom(&rom_size);
  if (!rom_data) return;

  ESP_ERROR_CHECK(tft_init(&io_handle, &panel_handle));
  esp_lcd_panel_invert_color(panel_handle, true);
  esp_lcd_panel_swap_xy(panel_handle, true);

  static struct gb_s gb;
  static struct priv_t priv =
  {
    .rom = NULL,
    .cart_ram = NULL
  };
  
  enum gb_init_error_e gb_ret;
  priv.rom = rom_data;
 
  gb_ret = gb_init(&gb, &gb_rom_read, &gb_cart_ram_read, &gb_cart_ram_write, &gb_error, &priv);

  ESP_LOGI(GB_TAG, "GB Emulator initialised");

  gb_init_lcd(&gb, &lcd_draw_line);

  const int x0 = (320 - 160) / 2;   // 80
  const int y0 = (240 - 144) / 2;   // 48
  
  while(1)
  {
    button_detect(&gb);
    gb_run_frame(&gb);
    esp_lcd_panel_draw_bitmap(panel_handle, x0, y0, x0 + LCD_WIDTH, y0 + LCD_HEIGHT, priv.fb);

    vTaskDelay(pdMS_TO_TICKS(10));
  }
}
