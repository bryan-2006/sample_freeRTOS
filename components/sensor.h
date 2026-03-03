#pragma once
#include <stdbool.h>

int dht11_read(int pin, float *humidity, float *temperature);
bool read_obstacle(int pin);