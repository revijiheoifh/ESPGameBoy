#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "esp_lcd_panel_ops.h"
#include "tft_init.h"

#define ENABLE_LCD 1
#define ENABLE_SOUND 0
#include "peanut_gb.h"          // include from this file only

#define GB_W 160
#define GB_H 144

static const char *TAG = "gbtest";

static struct gb_s gb;
static uint8_t rom[0x8000];             // fake 32 KB ROM, built at startup
static uint16_t *fb;
static int lines_this_frame;

static const uint16_t palette[4] = { 0xFFE0, 0x9DC1, 0x4B86, 0x20A2 };

static void build_fake_rom(void)
{
    memset(rom, 0x00, sizeof(rom));                 // 0x00 = NOP

    // Entry point: NOP, JP 0x0150
    rom[0x100] = 0x00; rom[0x101] = 0xC3; rom[0x102] = 0x50; rom[0x103] = 0x01;

    // Header fields: cart type 0, ROM size 0 (32 KB), RAM size 0
    rom[0x147] = 0x00; rom[0x148] = 0x00; rom[0x149] = 0x00;

    // Header checksum over 0x134..0x14C
    uint8_t x = 0;
    for (int i = 0x134; i <= 0x14C; i++) x = x - rom[i] - 1;
    rom[0x14D] = x;

    // Program at 0x150: write a stripe pattern into tile 0 at 0x8000, then spin
    const uint8_t prog[] = {
        0x21, 0x00, 0x80,   // LD HL,0x8000
        0x06, 0x08,         // LD B,8
        0x3E, 0xF0,         // loop: LD A,0xF0
        0x22,               //       LD (HL+),A
        0xAF,               //       XOR A
        0x22,               //       LD (HL+),A
        0x05,               //       DEC B
        0x20, 0xF8,         //       JR NZ,loop
        0x18, 0xFE,         // JR -2 (spin forever)
    };
    memcpy(&rom[0x150], prog, sizeof(prog));
}

uint8_t gb_rom_read(struct gb_s *gb, const uint_fast32_t addr) { return rom[addr]; }
uint8_t gb_cart_ram_read(struct gb_s *gb, const uint_fast32_t addr) { return 0xFF; }
void gb_cart_ram_write(struct gb_s *gb, const uint_fast32_t addr, const uint8_t v) {}
void gb_error(struct gb_s *gb, const enum gb_error_e err, const uint16_t addr) {
    ESP_LOGE(TAG, "gb_error %d at 0x%04x", err, addr);
}

void lcd_draw_line(struct gb_s *gb, const uint8_t pixels[GB_W], const uint_fast8_t line)
{
    lines_this_frame++;
    for (int x = 0; x < GB_W; x++) {
        fb[line * GB_W + x] = palette[pixels[x] & 3];
    }
}

void app_main(void)
{
    esp_lcd_panel_io_handle_t io_handle = NULL;
    esp_lcd_panel_handle_t panel_handle = NULL;
    ESP_ERROR_CHECK(tft_init(&io_handle, &panel_handle));

    fb = heap_caps_malloc(GB_W * GB_H * sizeof(uint16_t), MALLOC_CAP_DMA);
    assert(fb);
    memset(fb, 0, GB_W * GB_H * sizeof(uint16_t));

    build_fake_rom();

    enum gb_init_error_e err = gb_init(&gb, &gb_rom_read, &gb_cart_ram_read,
                                       &gb_cart_ram_write, &gb_error, NULL);
    ESP_LOGI(TAG, "gb_init returned %d (0 = OK)", err);
    if (err != GB_INIT_NO_ERROR) return;
    gb_init_lcd(&gb, &lcd_draw_line);

    const int x0 = (320 - GB_W) / 2, y0 = (240 - GB_H) / 2;   // adjust to your orientation
    int frames = 0;
    int64_t t_report = esp_timer_get_time();
    int64_t run_us_total = 0;

    while (1) {
        gb.direct.joypad = 0xFF;
        lines_this_frame = 0;

        int64_t t0 = esp_timer_get_time();
        gb_run_frame(&gb);
        run_us_total += esp_timer_get_time() - t0;

        if (frames == 0) ESP_LOGI(TAG, "first frame: lcd_draw_line called %d times (expect 144)", lines_this_frame);

        esp_lcd_panel_draw_bitmap(panel_handle, x0, y0, x0 + GB_W, y0 + GB_H, fb);
        frames++;

        int64_t now = esp_timer_get_time();
        if (now - t_report >= 1000000) {
            ESP_LOGI(TAG, "%d frames/s, avg gb_run_frame %lld us (need under ~16700)",
                     frames, run_us_total / frames);
            frames = 0; run_us_total = 0; t_report = now;
        }
        vTaskDelay(1);   // yield so the idle task and watchdog stay happy
    }
}
