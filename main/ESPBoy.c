#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include "tft_init.h"
#include "sd_card.h"
#include "game_handling.h"
#include "minigb_apu.h"
#include "driver/i2s_std.h"
#include "esp_rom_sys.h"

#define AUDIO_BUF_LEN ((unsigned)(AUDIO_SAMPLE_RATE * 70224ULL / 4194304) * 2)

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

  // sound
  i2s_chan_handle_t tx_handle;
  i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO, I2S_ROLE_MASTER);
  chan_cfg.auto_clear = true;
  i2s_new_channel(&chan_cfg, &tx_handle, NULL);

  i2s_std_config_t std_cfg = {
    .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(48000),
    .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
    .gpio_cfg = {
      .mclk = I2S_GPIO_UNUSED,
      .bclk = GPIO_NUM_8,
      .ws = GPIO_NUM_7,
      .dout = GPIO_NUM_21,
      .din = I2S_GPIO_UNUSED,
      .invert_flags = {
	.mclk_inv = false,
	.bclk_inv = false,
	.ws_inv = false,
      },
    },
  };

  i2s_channel_init_std_mode(tx_handle, &std_cfg);
  i2s_channel_enable(tx_handle);
  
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
  gb.direct.frame_skip = true;

  const int x0 = (320 - 160) / 2;   // 80
  const int y0 = (240 - 144) / 2;   // 48

  static int16_t audio_buff[AUDIO_BUF_LEN];
  
  
  while(1)
  {
    button_detect(&gb);
    gb_run_frame(&gb);
    esp_lcd_panel_draw_bitmap(panel_handle, x0, y0, x0 + LCD_WIDTH, y0 + LCD_HEIGHT, priv.fb);

    audio_callback(NULL, (uint8_t *)audio_buff, sizeof(audio_buff));

    for(int i = 0; i < AUDIO_BUF_LEN; i++)
    {
      audio_buff[i] >>= 2;
    }

    size_t bytes_written;
    
    i2s_channel_write(tx_handle, audio_buff, sizeof(audio_buff), &bytes_written, portMAX_DELAY);

    vTaskDelay(pdMS_TO_TICKS(1));
  }
}
