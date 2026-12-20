#pragma once
#include "lab_ui.h"
#include "expansion.h"
namespace lab { namespace nfc {
void open(const Wiring&);
bool handle(Event);
bool poll();
void draw();
const char* status();
} }
