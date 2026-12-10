#pragma once
#include <pebble.h>

void messaging_init(void (*message_processed_callback)(bool settings_changed));
void messaging_requestNewWeatherData();
