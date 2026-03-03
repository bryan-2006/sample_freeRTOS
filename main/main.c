/*

SENSOR TASK (low)
- read DHT11, obstacle sensor, sound level --2s--> sensorDataQueue
                                                        |
                                                        |
                                                        |
CONTROL TASK (medium)                                   |
- receive sensor data <---------------------------------+
- print temp/humidity
- detect obstacle -------> controlCommandQueue
                                    |
                                    |
                                    |
OUTPUT TASK (high)                  |
- handle output (LED) <-------------+

*/

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/event_groups.h"
#include "driver/gpio.h"
#include "led_strip.h"
#include <stdio.h>
#include <stdbool.h>

#include "types.h"
#include "sensor.h"
#include "control.h"
#include "output.h"
#include "pins.h"

// queues and event groups
QueueHandle_t sensorDataQueue;
QueueHandle_t controlCommandQueue;
SemaphoreHandle_t uartMutex;

// LED strip handle for addressable RGB LED
led_strip_handle_t led_strip;

// sensor (LOW)
void sensor_task(void *pvParameter)
{
    SensorData data;
    while (1)
    {
        // read sensors
        dht11_read(DHT11_PIN, &data.humidity, &data.temperature);
        data.obstacleDetected = read_obstacle(OBSTACLE_PIN);
        // send to queue
        xQueueSend(sensorDataQueue, &data, portMAX_DELAY);
        vTaskDelay(pdMS_TO_TICKS(2000)); // sleep 2s
    }
}

// control/decision (MEDIUM)
void control_task(void *pvParameter)
{
    SensorData data;
    ControlCommand cmd = CMD_NONE;
    while (1)
    {
        if (xQueueReceive(sensorDataQueue, &data, portMAX_DELAY))
        {
            // Display temperature and humidity
            printf("Temperature: %.1f°C, Humidity: %.1f%%\n", data.temperature, data.humidity);

            // Check for obstacle
            if (data.obstacleDetected)
            {
                cmd = CMD_OBSTACLE;
                printf("Obstacle detected!\n");
            }
            else
            {
                cmd = CMD_NONE;
            }
            // send to output task
            xQueueSend(controlCommandQueue, &cmd, portMAX_DELAY);
        }
    }
}

// output task (HIGH)
void output_task(void *pvParameter)
{
    ControlCommand cmd;
    while (1)
    {
        if (xQueueReceive(controlCommandQueue, &cmd, portMAX_DELAY))
        {
            // Turn on LED for obstacle detection
            if (cmd == CMD_OBSTACLE)
            {
                led_strip_set_pixel(led_strip, 0, 255, 0, 0); // Red
                led_strip_refresh(led_strip);
                printf("LED ON - Obstacle!\n");
            }
            else
            {
                led_strip_clear(led_strip);
                led_strip_refresh(led_strip);
            }
        }
    }
}

// no UI task anymore

// main
void app_main()
{

    sensorDataQueue = xQueueCreate(8, sizeof(SensorData));         // q that can hold 8 SensorData structs
    controlCommandQueue = xQueueCreate(8, sizeof(ControlCommand)); // q that can hold 8 ControlCommand enums
    uartMutex = xSemaphoreCreateMutex();

    // Configure addressable RGB LED (WS2812) on GPIO 48
    led_strip_config_t strip_config = {
        .strip_gpio_num = LED_PIN,
        .max_leds = 1,
    };
    led_strip_rmt_config_t rmt_config = {
        .resolution_hz = 10 * 1000 * 1000, // 10MHz
        .flags.with_dma = false,
    };
    ESP_ERROR_CHECK(led_strip_new_rmt_device(&strip_config, &rmt_config, &led_strip));
    led_strip_clear(led_strip);

    // Blink LED at startup to verify it works
    printf("Testing RGB LED on GPIO %d...\n", LED_PIN);
    for (int i = 0; i < 3; i++)
    {
        led_strip_set_pixel(led_strip, 0, 0, 255, 0); // Green
        led_strip_refresh(led_strip);
        vTaskDelay(pdMS_TO_TICKS(200));
        led_strip_clear(led_strip);
        led_strip_refresh(led_strip);
        vTaskDelay(pdMS_TO_TICKS(200));
    }
    printf("LED test complete\n");

    // Configure obstacle sensor GPIO as input
    gpio_set_direction(OBSTACLE_PIN, GPIO_MODE_INPUT);

    // Create tasks with priorities
    xTaskCreatePinnedToCore(sensor_task, "SensorTask", 2048, NULL, 1, NULL, 0);   // Low
    xTaskCreatePinnedToCore(control_task, "ControlTask", 2048, NULL, 2, NULL, 0); // Medium
    xTaskCreatePinnedToCore(output_task, "OutputTask", 2048, NULL, 3, NULL, 1);   // High
}