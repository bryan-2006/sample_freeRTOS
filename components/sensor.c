#include "sensor.h"
#include "pins.h"
#include "driver/gpio.h"
#include "esp_rom_sys.h"
#include <stdbool.h>

/*
 * DHT11 uses a custom 1-wire protocol:
 * 1. ESP32 pulls pin LOW for 18ms to wake sensor
 * 2. ESP32 releases pin, sensor responds
 * 3. Sensor sends 40 bits (humidity, temp, checksum)
 * 4. Each bit: LOW period, then HIGH period
 *    - Short HIGH (~26us) = 0
 *    - Long HIGH (~70us) = 1
 */
int dht11_read(int pin, float *humidity, float *temperature)
{
    uint8_t data[5] = {0};

    // Step 1: Wake up sensor - pull LOW 18ms, then release
    gpio_set_direction(pin, GPIO_MODE_OUTPUT);
    gpio_set_level(pin, 0);
    esp_rom_delay_us(18000);
    gpio_set_level(pin, 1);
    esp_rom_delay_us(20);
    gpio_set_direction(pin, GPIO_MODE_INPUT);

    // Step 2: Wait for sensor response (it pulls low, then high)
    int timeout = 100;
    while (gpio_get_level(pin) == 1 && timeout--)
        esp_rom_delay_us(1);
    timeout = 100;
    while (gpio_get_level(pin) == 0 && timeout--)
        esp_rom_delay_us(1);
    timeout = 100;
    while (gpio_get_level(pin) == 1 && timeout--)
        esp_rom_delay_us(1);

    // Step 3: Read 40 bits - measure how long each HIGH pulse lasts
    for (int i = 0; i < 40; i++)
    {
        // Wait for LOW to end
        timeout = 70;
        while (gpio_get_level(pin) == 0 && timeout--)
            esp_rom_delay_us(1);

        // Measure HIGH duration
        int high_time = 0;
        while (gpio_get_level(pin) == 1 && high_time < 100)
        {
            esp_rom_delay_us(1);
            high_time++;
        }

        // Long HIGH = 1, short HIGH = 0
        data[i / 8] <<= 1;
        if (high_time > 28)
            data[i / 8] |= 1;
    }

    // Data format: [humidity_int, humidity_dec, temp_int, temp_dec, checksum]
    *humidity = (float)data[0];
    *temperature = (float)data[2];
    return 0; // No checksum - just return success
}

// Obstacle sensor: returns true when something is blocking it
bool read_obstacle(int pin)
{
    return !gpio_get_level(pin); // Active-low: LOW = blocked
}
