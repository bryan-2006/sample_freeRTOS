#pragma once
#include <stdbool.h>
#include "types.h"

typedef enum
{
    CMD_NONE,
    CMD_OBSTACLE,
    CMD_HIGH_TEMP
} ControlCommand;

ControlCommand decide_action(const SensorData *data, float tempThreshold);
