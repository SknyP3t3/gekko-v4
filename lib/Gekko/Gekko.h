#pragma once
#include <Adafruit_SSD1306.h>

class Gekko {
public:
  enum class Pose : uint8_t { Boot, Idle, Blink, Scanning, Success, Error, Sleep };
  void trigger(Pose pose, uint32_t now, uint32_t duration=2000);
  void demo(uint32_t now);
  void cancel();
  bool visible() const { return showing; }
  // Returns true while the mascot owns the display.
  bool tick(Adafruit_SSD1306& panel, uint8_t address, uint32_t now);
private:
  void select(Pose pose, uint32_t now);
  bool sendChunk(Adafruit_SSD1306& panel, uint8_t address);
  Pose state = Pose::Boot;
  uint32_t since=0, started=0, limit=0;
  uint16_t last=0xffff, offset=1024;
  bool showing=false, testing=false, ambient=false;
  uint8_t step=0;
};
extern Gekko gekko;
