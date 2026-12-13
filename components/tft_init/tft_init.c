#include "tft_init.h"

static const char *LCD_TAG = "LCD";

esp_err_t tft_init(esp_lcd_panel_io_handle_t *io_handle, esp_lcd_panel_handle_t *panel_handle, spi_device_handle_t *spi_handle)
{
    ESP_LOGI(LCD_TAG, "Initialize SPI bus");
    //const spi_bus_config_t bus_config = ILI9341_PANEL_BUS_SPI_CONFIG(tftCLK, tftMOSI, tftHRes * 80 * sizeof(uint16_t));
    //ESP_ERROR_CHECK(spi_bus_initialize(LCD_HOST, &bus_config, SPI_DMA_CH_AUTO));

    /*const spi_device_interface_config_t intrfc_cfg = {
      .spics_io_num = tftCS,
      .clock_speed_hz = 1*1000*1000,
      .queue_size = 7,
    };

    ESP_ERROR_CHECK(spi_bus_add_device(LCD_HOST, &intrfc_cfg, spi_handle));*/
    
    ESP_LOGI(LCD_TAG, "Install panel IO");
    
    const esp_lcd_panel_io_spi_config_t io_config = ILI9341_PANEL_IO_SPI_CONFIG(tftCS, tftDC, NULL, NULL);
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_HOST, &io_config, io_handle));

    ESP_LOGI(LCD_TAG, "Install ILI9341 panel driver");
    
    const esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = tftRST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR,
        .bits_per_pixel = 16,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_ili9341(*io_handle, &panel_config, panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_reset(*panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_init(*panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(*panel_handle, true));

    return ESP_OK;
}
