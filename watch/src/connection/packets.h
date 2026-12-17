#pragma once

#include "pebble.h"

void send_watch_welcome();
void send_trigger_action(uint16_t id, const char* name, const char* parameter);
void send_list_item_selected(const uint16_t index);
void packets_init();