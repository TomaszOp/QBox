idf_component_register(
    SRCS "board.c" "lcd.c" "sdcard.c" "audio_i2s.c" "es8311.c" "power.c" "buttons.c" "parallel.c" "diag.c"
         "net/wifi.c" "net/webpad.c" "net/language.c"
    INCLUDE_DIRS "include" "../../include"
    PRIV_INCLUDE_DIRS "." "net"
    EMBED_TXTFILES "net/web/index.html"
    PRIV_REQUIRES esp_driver_gpio esp_driver_spi esp_driver_i2s esp_driver_i2c
                  esp_driver_sdspi esp_driver_sdmmc sdmmc fatfs vfs
                  esp_timer esp_system heap
                  esp_wifi esp_netif esp_event esp_http_server nvs_flash lwip esp_rom esp_app_format)
