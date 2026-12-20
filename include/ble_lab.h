#pragma once
#include "lab_ui.h"
namespace lab { namespace ble {
void open();
bool handle(Event);
bool poll();
bool busy();
void draw();
unsigned count();
} }
