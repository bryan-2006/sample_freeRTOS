#include "control.h"
#include "types.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include <stdbool.h>

ControlCommand decide_action(const SensorData *data, float tempThreshold)
{
    if (data->obstacleDetected)
    {
        return CMD_OBSTACLE;
    }
    else if (data->temperature > tempThreshold)
    {
        return CMD_HIGH_TEMP;
    }
    return CMD_NONE;
}
