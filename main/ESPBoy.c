#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "tft_init.h"
#include "peanut_gb.h"
#include "sd_card.h"

#define ENABLE_LCD 1
#define ENABLE_SOUND 0
#define GB_W 160
#define GB_H 144

esp_lcd_panel_io_handle_t io_handle = NULL;
esp_lcd_panel_handle_t panel_handle = NULL;

static uint16_t palette[4] = {
    0xFFFF,
    0x55AD, // 0xAD55 byte-swapped
    0xAA52, // 0x52AA byte-swapped
    0x0000
};

static uint16_t *line_buf;

void lcd_init_buf(void)
{
  line_buf = heap_caps_malloc(GB_W * sizeof(uint16_t), MALLOC_CAP_DMA);
}

/*struct priv_t
{
  uint8_t *rom;
  // uint8_t *cart_ram; This is save file but Im gonna ignore this for now
  uint16_t fb[LCD_HEIGHT][LCD_WIDTH];

};

static uint8_t gb_rom_read(struct gb_s *gb, const uint_fast32_t addr)
{
  const struct priv_t * const p = gb->direct.priv;
  return p->rom[addr];
}*/

void lcd_draw_line(const uint8_t pixel[GB_W], const uint_fast8_t line)
{
  for(int x = 0; x < GB_W; x++)
  {
    line_buf[x] = palette[pixel[x] & 3];
  }
  int x0 = 80;
  int y0 = 48 + line;
  esp_lcd_panel_draw_bitmap(panel_handle, x0, y0, x0 + GB_W, y0 + 1, line_buf);
}


void app_main(void)
{ 
  ESP_ERROR_CHECK(tft_init(&io_handle, &panel_handle));
  esp_lcd_panel_invert_color(panel_handle, true);
  
  sd_init();  
  size_t rom_size;
  uint8_t *rom_data = sd_read_rom(&rom_size);
  if (!rom_data) return;

  lcd_init_buf();

  
  uint8_t pixels[GB_W] = {0x5A};
  lcd_draw_line(pixels, 20);
}
