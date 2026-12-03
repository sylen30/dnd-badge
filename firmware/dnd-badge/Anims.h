#pragma once
#include <Arduino.h>
#include <FS.h>

// Plays .anim files stored in LittleFS under /anims (see tools/zip2anim.py
// for the file layout). Files play in filename order, so prefix them with a
// number ("01-d20.anim") to set the order.
//
// Only one frame is held in RAM at a time; the rest stays in flash.
class Anims {
 public:
  static const uint8_t MAX_FILES = 40;
  static const uint8_t MAX_LEDS = 32;
  static const uint16_t FRAME_BYTES = 1024;  // 128 x 64 / 8

  // Mounts LittleFS and lists /anims. Safe to call if nothing was flashed.
  void begin();

  uint8_t count() const { return _count; }
  const char* title(uint8_t i) const;

  // Starts animation i from its first frame.
  void select(uint8_t i);

  // Moves to the next frame when the current one's time is up.
  // Returns true if a new frame was loaded.
  bool update();

  // Current frame picture, XBM bit order: pass to u8g2.drawXBM(0, 0, 128, 64, ...).
  const uint8_t* bitmap() const { return _bitmap; }

  // LED colours for the current frame, as designed (16 LEDs, LED 0 at the
  // top, clockwise). ledCount() is 0 if the file has no LED data.
  uint8_t ledCount() const { return _ledCount; }
  void led(uint8_t i, uint8_t& r, uint8_t& g, uint8_t& b) const;

 private:
  bool loadFrame(uint16_t n);

  struct Entry {
    char path[40];
    char title[33];
  };
  Entry _files[MAX_FILES];
  uint8_t _count = 0;

  File _file;
  int16_t _current = -1;
  uint16_t _frames = 0;
  uint16_t _frame = 0;
  uint16_t _ms = 100;
  uint32_t _frameStart = 0;
  uint8_t _ledCount = 0;
  uint8_t _leds[MAX_LEDS * 3];
  uint8_t _bitmap[FRAME_BYTES];
};

extern Anims anims;
