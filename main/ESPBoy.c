#include <stdlib.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_lcd_ili9341.h"
#include "driver/spi_common.h"
#include "esp_lcd_io_spi.h"
#include "esp_lcd_types.h"


#define tftMISO 13 
#define tftCLK 12
#define tftMOSI 11
#define tftDC 9
#define tftRST 3
#define tftCS 10
#define tftHRes 320

void app_main(void)
{
  const spi_bus_config_t bus_config = ILI9341_PANEL_BUS_SPI_CONFIG(tftCLK, tftMOSI, tftHRes * 80 * sizeof(uint16_t));
  esp_lcd_panel_io_handle_t io_handle = NULL;
  const esp_lcd_panel_io_spi_config_t io_config = ILI9341_PANEL_IO_SPI_CONFIG(tftCS, tftDC, NULL, NULL);

  esp_lcd_panel_handle_t panel_handle = NULL;

  const esp_lcd_panel_dev_config_t panel_config = {
    .reset_gpio_num = tftRST,
    .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
    .bits_per_pixel = 16,
  };

}
