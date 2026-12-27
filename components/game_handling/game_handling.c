#define PEANUT_GB_HEADER_ONLY
#include "game_handling.h"


uint8_t audio_read(uint16_t addr)
{
  return minigb_apu_audio_read(&apu, addr);
}

void audio_write(uint16_t addr, uint8_t val)
{
  minigb_apu_audio_write(&apu, addr, val); 
}

void audio_callback(void *ptr, uint8_t *data, int len)
{
  minigb_apu_audio_callback(&apu, (void *)data);
}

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

void button_define(gpio_num_t button_num, gpio_mode_t io, gpio_pullup_t up, gpio_pulldown_t down, gpio_int_type_t intr)
{
  gpio_config_t io_conf = {
    .pin_bit_mask = (1ULL << button_num),
    .mode = io,
    .pull_up_en = up,
    .pull_down_en = down,
    .intr_type = intr
  };
  gpio_config(&io_conf);
}

void button_init()
{
  button_define(LATCH_PIN, GPIO_MODE_OUTPUT, GPIO_PULLUP_DISABLE, GPIO_PULLDOWN_DISABLE, GPIO_INTR_DISABLE);
  button_define(CLK_PIN_SHIFT_REG, GPIO_MODE_OUTPUT, GPIO_PULLUP_DISABLE, GPIO_PULLDOWN_DISABLE, GPIO_INTR_DISABLE);
  button_define(DATA_PIN, GPIO_MODE_INPUT, GPIO_PULLUP_DISABLE, GPIO_PULLDOWN_DISABLE, GPIO_INTR_DISABLE);
}

void button_detect(struct gb_s *gb)
{
  uint8_t stored_state = 0x00;
  uint8_t state = 0xFF;
  gpio_set_level(LATCH_PIN, 0);
  gpio_set_level(LATCH_PIN, 1);

  for(int i = 0; i < NUM_OF_BITS; i++)
  {
    int data = gpio_get_level(DATA_PIN);
    stored_state |= data << (NUM_OF_BITS - 1 - i);
    gpio_set_level(CLK_PIN_SHIFT_REG, 1);
    gpio_set_level(CLK_PIN_SHIFT_REG, 0);
  }

  // DON'T LOOK AT ME! IM HIDEOUS!!!! D:
  if (stored_state == 0xEF) state = 0xBF;
  if (stored_state == 0xDF) state = 0xDF;
  if (stored_state == 0xBF) state = 0x7F;
  if (stored_state == 0x7F) state = 0xEF;
  if (stored_state == 0xFE) state = 0xFB;
  if (stored_state == 0xFD) state = 0xF7;
  if (stored_state == 0xF7) state = 0xFE;
  if (stored_state == 0xFB) state = 0xFD;
  if (stored_state == 0xF0) state = 0xF0;
  gb->direct.joypad = state;
}
