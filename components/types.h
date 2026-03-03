#pragma once // makes sure header file is included only once during a single compilation
#include <stdbool.h>

typedef struct
{
    float temperature;
    float humidity;
    bool obstacleDetected;
} SensorData;
