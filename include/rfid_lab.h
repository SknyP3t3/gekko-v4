#pragma once
#include "lab_ui.h"
#include "expansion.h"
namespace lab { namespace rfid {
void open(const Wiring&);
bool handle(Event);
bool poll();
void draw();
unsigned count();
} }
