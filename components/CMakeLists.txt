idf_component_register(
    SRCS "sensor.c" "control.c" "output.c"
    INCLUDE_DIRS "."
    REQUIRES esp_driver_gpio esp_rom esp_adc
)
