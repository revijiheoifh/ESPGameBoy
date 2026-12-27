#ifndef GAME_HANDLING
#define GAME_HANDLING

#include "minigb_apu.h"
#include <stdint.h>
#include <stdlib.h>
#include "driver/gpio.h"

#define ENABLE_SOUND 1

uint8_t audio_read(uint16_t addr);
void audio_write(uint16_t addr, uint8_t val);
void audio_callback(void *ptr, uint8_t *data, int len);


static struct minigb_apu_ctx apu;

#include "peanut_gb.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

#define ENABLE_LCD 1

#define GB_W 160
#define GB_H 144
#define LCD_PALETTE_ALL 0x30

#define LATCH_PIN 4
#define CLK_PIN_SHIFT_REG 5
#define DATA_PIN 6

#define NUM_OF_BITS 8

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

uint8_t gb_rom_read(struct gb_s *gb, const uint_fast32_t addr);
uint8_t gb_cart_ram_read(struct gb_s *gb, const uint_fast32_t addr);
void gb_cart_ram_write(struct gb_s *gb, const uint_fast32_t addr, const uint8_t val);
uint8_t __gb_read(struct gb_s *gb, uint16_t addr);
void gb_error(struct gb_s *gb, const enum gb_error_e gb_err, const uint16_t addr);
void lcd_draw_line(struct gb_s *gb, const uint8_t pixels[GB_W], const uint_fast8_t line);

void button_define(gpio_num_t button_num, gpio_mode_t io, gpio_pullup_t up, gpio_pulldown_t down, gpio_int_type_t intr);

void button_init();
void button_detect(struct gb_s *gb);

#endif
