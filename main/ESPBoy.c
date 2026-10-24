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
#include "peanut_gb.h"
#include "tft_init.h"

void app_main(void)
{
  esp_lcd_panel_io_handle_t io_handle = NULL;
  esp_lcd_panel_handle_t panel_handle = NULL;

  ESP_ERROR_CHECK(tft_init(&io_handle, &panel_handle));
}
