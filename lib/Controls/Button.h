#pragma once
#include <stdint.h>
enum Event { None, Tap, Hold };
class Button {
  bool raw = false, down = false, fired = false;
  uint32_t changed = 0, pressed = 0;
public:
  Event poll(bool input, uint32_t now) {
    if (input != raw) { raw = input; changed = now; }
    if (raw != down && now - changed >= 30) {
      down = raw;
      if (!down) return fired ? None : Tap;
      fired = false;
      pressed = now;
    }
    if (down && raw && !fired && now - pressed >= 650) {
      fired = true;
      return Hold;
    }
    return None;
  }
};
