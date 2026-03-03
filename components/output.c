#include "output.h"
#include "pins.h"
#include "driver/gpio.h"

void handle_output(ControlCommand cmd)
{
    // Light up inbuilt LED only if obstacle detected
    gpio_set_level(LED_PIN, cmd == CMD_OBSTACLE);
}
