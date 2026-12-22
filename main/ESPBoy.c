#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "tft_init.h"
#include "sd_card.h"
#include "minigb_apu.h"
#include "driver/i2s_pdm.h"
#include "pwm_audio.h"

#define STREAM_LEN (AUDIO_SAMPLE_RATE * 70224ULL / 4194304 * 2)
#define ENABLE_SOUND 1

uint8_t audio_read(uint16_t addr);
void audio_write(uint16_t addr, uint8_t val);
pwm_audio_config_t pac;
static audio_sample_t stream[STREAM_LEN];

#include "peanut_gb.h"

#define ENABLE_LCD 1
#define GB_W 160
#define GB_H 144
#define LCD_PALETTE_ALL 0x30

static const char *GB_TAG = "gb";

esp_lcd_panel_io_handle_t io_handle = NULL;
esp_lcd_panel_handle_t panel_handle = NULL;

// Block for emulating GB
static uint16_t palette[4] = {
    0xFFFF,
    0x55AD, // 0xAD55 byte-swapped
    0xAA52, // 0x52AA byte-swapped
    0x0000
};

struct priv_t
{
  uint8_t *rom;
  uint8_t *cart_ram;
  size_t save_size;
  uint16_t fb[GB_H][GB_W];
};

static struct minigb_apu_ctx apu;

uint8_t gb_rom_read(struct gb_s *gb, const uint_fast32_t addr)
{
  const struct priv_t * const p = gb ->direct.priv;
  return p->rom[addr];
}

uint8_t gb_cart_ram_read(struct gb_s *gb, const uint_fast32_t addr)
{
  const struct priv_t * const p = gb->direct.priv;
  return p->cart_ram[addr];
}

void gb_cart_ram_write(struct gb_s *gb, const uint_fast32_t addr, const uint8_t val)
{
  const struct priv_t * const p = gb->direct.priv;
  p->cart_ram[addr] = val;
}

uint8_t audio_read(uint16_t addr)
{
  return minigb_apu_audio_read(&apu, addr);
}

void audio_write(uint16_t addr, uint8_t val)
{
  minigb_apu_audio_write(&apu, addr, val);
}

void audio_callback(uint8_t *data, int len)
{
  minigb_apu_audio_callback(&apu, (void *)data);
}

void gb_error(struct gb_s *gb, const enum gb_error_e gb_err, const uint16_t addr)
{
  static const char *gb_err_str[GB_INVALID_MAX] = {
    "UNKNOWN",
    "INVALID OPCODE",
    "INVALID READ",
    "INVALID WRITE",
    ""
  };

  uint8_t instr_byte = __gb_read(gb, addr);

  if (addr >= 0x4000 && addr < 0x8000) {
    /* Switchable ROM bank area: also report which bank and the real file offset. */
    uint32_t rom_offset = (uint32_t)(addr - 0x4000) +
                          (uint32_t)gb->selected_rom_bank * 0x4000;
    ESP_LOGE(GB_TAG, "%s at 0x%04X (bank %d, file offset 0x%lX), byte %02X",
             gb_err_str[gb_err], addr, gb->selected_rom_bank,
             (unsigned long)rom_offset, instr_byte);
  } else {
    ESP_LOGE(GB_TAG, "%s at 0x%04X, byte %02X",
             gb_err_str[gb_err], addr, instr_byte);
  }

  ESP_LOGE(GB_TAG, "Emulator halted.");

  /* Stop here so the message stays readable. Swap for esp_restart() if you'd rather reboot. */
  while (1) {
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

void lcd_draw_line(struct gb_s *gb, const uint8_t pixels[GB_W], const uint_fast8_t line)
{
  struct priv_t *priv = gb->direct.priv;
  for(unsigned int x = 0; x < GB_W; x++)
  {
    priv->fb[line][x] = palette[pixels[x] & 3];
  }
}

// buttons
typedef struct {
  gpio_num_t pin;
  uint8_t mask;
  
} buttons_t;

static const buttons_t button_map[] = {
  {GPIO_NUM_4, JOYPAD_UP},
  {GPIO_NUM_5, JOYPAD_RIGHT},
  {GPIO_NUM_6, JOYPAD_DOWN},
  {GPIO_NUM_7, JOYPAD_LEFT},
  {GPIO_NUM_1, JOYPAD_B},
  //{GPIO_NUM_2, JOYPAD_A},
  {GPIO_NUM_21, JOYPAD_START},
  {GPIO_NUM_8, JOYPAD_SELECT},
};

void button_init()
{
  for(int i = 0; i < sizeof(button_map)/sizeof(button_map[0]); i++)
  {
    gpio_config_t io_conf = {
      .pin_bit_mask = (1ULL << button_map[i].pin),
      .mode = GPIO_MODE_INPUT,
      .pull_down_en = GPIO_PULLDOWN_ENABLE,
      .pull_up_en = GPIO_PULLUP_DISABLE,
      .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&io_conf);
  }
}

void button_read(struct gb_s *gb)
{
    uint8_t state = 0xFF;

    for (int i = 0; i < sizeof(button_map) / sizeof(button_map[0]); i++)
    {
        int level = gpio_get_level(button_map[i].pin);
        if (level == 1)
        {
            state &= ~button_map[i].mask;
        }
    }

    gb->direct.joypad = state;
}

// implement pwm stuff here
void audio_set_play()
{
  pac.duty_resolution = LEDC_TIMER_10_BIT;
  pac.gpio_num_left = GPIO_NUM_2;
  pac.ledc_channel_left = LEDC_CHANNEL_0;
  pac.ledc_timer_sel = LEDC_TIMER_0;
  pac.ringbuf_len = 1024 * 8;
  pac.gpio_num_right = -1;

  pwm_audio_init(&pac);
  pwm_audio_set_param(AUDIO_SAMPLE_RATE, 16, 1);
  pwm_audio_start();
}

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

  minigb_apu_audio_init(&apu);
  audio_set_play();
  
  while(1)
  {
    button_read(&gb);
    gb_run_frame(&gb);
    esp_lcd_panel_draw_bitmap(panel_handle, x0, y0, x0 + LCD_WIDTH, y0 + LCD_HEIGHT, priv.fb);

    audio_callback((uint8_t* )stream, sizeof(stream));

    size_t written = 0;
    
    pwm_audio_write((uint8_t *)stream, sizeof(stream) / 2, &written, portMAX_DELAY);

    vTaskDelay(1);
  }
}
