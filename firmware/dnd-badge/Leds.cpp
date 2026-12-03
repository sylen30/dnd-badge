#include "Leds.h"
#include <Adafruit_NeoPixel.h>
#include "Anims.h"
#include "config.h"

static Adafruit_NeoPixel ring(LED_COUNT, PIN_LED_DATA, NEO_GRB + NEO_KHZ800);
static const uint16_t LED_FRAME_MS = 20;
static uint32_t lastShow = 0;

void Leds::begin() {
  ring.begin();
  ring.setBrightness(LED_MAX_BRIGHTNESS);
  ring.clear();
  ring.show();
}

void Leds::off() {
  ring.clear();
  ring.show();
}

// Position of physical LED i around the ring, 0..1 starting at the top, clockwise.
static float ledAngle(uint8_t i) {
  int16_t k = (int16_t)i - LED_TOP_INDEX;
  if (LED_REVERSE) k = -k;
  k = ((k % LED_COUNT) + LED_COUNT) % LED_COUNT;
  return (float)k / LED_COUNT;
}

// Colour of the design ring at a given angle, blending the two nearest design LEDs.
static uint32_t sampleDesign(float a) {
  uint8_t n = anims.ledCount();
  if (!n) return 0;
  float pos = a * n;
  uint8_t i0 = (uint8_t)pos % n, i1 = (i0 + 1) % n;
  float f = pos - floorf(pos);
  uint8_t r0, g0, b0, r1, g1, b1;
  anims.led(i0, r0, g0, b0);
  anims.led(i1, r1, g1, b1);
  return Adafruit_NeoPixel::Color(r0 + (r1 - r0) * f, g0 + (g1 - g0) * f, b0 + (b1 - b0) * f);
}

void Leds::update(const Settings& s, bool syncWithAnim) {
  uint32_t now = millis();
  if (now - lastShow < LED_FRAME_MS) return;
  lastShow = now;

  ring.clear();
  switch (s.ledMode) {
    case LedMode::SYNC:
      if (syncWithAnim)
        for (uint8_t i = 0; i < LED_COUNT; i++) ring.setPixelColor(i, sampleDesign(ledAngle(i)));
      break;
    case LedMode::SEPARATE: {
      uint16_t base = now * 8;  // one full colour turn every ~8 s
      for (uint8_t i = 0; i < LED_COUNT; i++)
        ring.setPixelColor(i, ring.gamma32(ring.ColorHSV(base + (uint32_t)i * 65536 / LED_COUNT, 255, 160)));
      break;
    }
    default:
      break;
  }
  ring.show();
}
