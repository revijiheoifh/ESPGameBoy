#ifndef TFT_SCREEN
#define TFT_SCREEN

#include <stdlib.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_lcd_ili9341.h"
#include "driver/spi_common.h"
#include "esp_lcd_io_spi.h"
#include "esp_lcd_types.h"
#include "esp_log.h"
#include "esp_lcd_panel_ops.h"
#include <dirent.h>

#define tftMISO 18 
#define tftCLK 17
#define tftMOSI 16
#define tftDC 9
#define tftRST 3
#define tftCS 10
#define tftVRes 240
#define tftHRes 320
#define LCD_HOST SPI3_HOST

static const char *LCD_TAG;
esp_err_t tft_init(esp_lcd_panel_io_handle_t *io_handle, esp_lcd_panel_handle_t *panel_handle, spi_device_handle_t *spi_handle);

#endif
