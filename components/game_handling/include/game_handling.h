#ifndef GAME_HANDLING
#define GAME_HANDLING

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "peanut_gb.h"
#include "driver/gpio.h"

#define ENABLE_LCD 1
#define ENABLE_SOUND 0
#define GB_W 160
#define GB_H 144
#define LCD_PALETTE_ALL 0x30

static const char *GB_TAG = "gb";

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
  {GPIO_NUM_2, JOYPAD_A},
  {GPIO_NUM_21, JOYPAD_START},
  {GPIO_NUM_8, JOYPAD_SELECT},
};

uint8_t gb_rom_read(struct gb_s *gb, const uint_fast32_t addr);
uint8_t gb_cart_ram_read(struct gb_s *gb, const uint_fast32_t addr);
void gb_cart_ram_write(struct gb_s *gb, const uint_fast32_t addr, const uint8_t val);
uint8_t __gb_read(struct gb_s *gb, uint16_t addr);
void gb_error(struct gb_s *gb, const enum gb_error_e gb_err, const uint16_t addr);
void lcd_draw_line(struct gb_s *gb, const uint8_t pixels[GB_W], const uint_fast8_t line);
void button_init();
void button_read(struct gb_s *gb);


#endif
