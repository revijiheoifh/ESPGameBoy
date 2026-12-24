#define PEANUT_GB_HEADER_ONLY
#include "game_handling.h"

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
