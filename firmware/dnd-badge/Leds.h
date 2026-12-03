#pragma once
#include <Arduino.h>
#include "Settings.h"

// Drives the WS2812B ring.
//   OFF       all dark
//   SYNC      follows the LED colours stored in the playing .anim file
//   SEPARATE  slow rainbow that ignores the screen
//
// The animations were designed for a 16-LED ring (LED 0 at the top,
// clockwise). The badge ring can have any count: each real LED takes the
// colour of the design at its angle around the ring.
class Leds {
 public:
  void begin();
  // syncWithAnim: true while a file animation is on screen.
  void update(const Settings& s, bool syncWithAnim);
  void off();
};
