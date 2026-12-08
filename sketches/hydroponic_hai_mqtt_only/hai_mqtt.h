#pragma once

#include <stdint.h>

void startHaiMqtt();
void submitHaiAirSample(float temperature, float humidity, uint32_t sampledAt);
