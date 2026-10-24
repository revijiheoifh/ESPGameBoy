idf_component_register(
    SRCS "tft_init.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_lcd
    PRIV_REQUIRES driver esp_lcd_ili9341
)