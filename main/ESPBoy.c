#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "esp_lcd_panel_ops.h"
#include "tft_init.h"
#include "peanut_gb.h"
#include "driver/sdspi_host.h"

#define CS_PIN_SD 15
#define MOSI_PIN_SD 16
#define CLK_PIN_SD 17
#define MISO_PIN_SD 18

void app_main(void)
{
  esp_lcd_panel_io_handle_t io_handle = NULL;
  esp_lcd_panel_handle_t panel_handle = NULL;
  ESP_ERROR_CHECK(tft_init(&io_handle, &panel_handle));
}
