idf_component_register(SRCS "ESPBoy.c"
                    INCLUDE_DIRS "."
		    REQUIRES peanut_gb tft_init fatfs sd_card game_handling minigb_apu esp_driver_i2s
		    PRIV_REQUIRES esp_timer esp_driver_sdspi sdmmc)
