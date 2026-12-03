#include "Anims.h"
#include <LittleFS.h>

Anims anims;

static const uint8_t HEADER_BYTES = 64;

static uint16_t rd16(const uint8_t* p) { return p[0] | (p[1] << 8); }

void Anims::begin() {
  _count = 0;
  // false = don't format if there's no filesystem yet; we just run without files.
  if (!LittleFS.begin(false)) {
    Serial.println(F("[anims] no LittleFS image, using built-in animations only"));
    return;
  }

  File dir = LittleFS.open("/anims");
  if (!dir || !dir.isDirectory()) {
    Serial.println(F("[anims] /anims not found"));
    return;
  }

  for (File f = dir.openNextFile(); f && _count < MAX_FILES; f = dir.openNextFile()) {
    String name = f.name();
    if (f.isDirectory() || !name.endsWith(".anim")) continue;

    uint8_t h[HEADER_BYTES];
    if (f.read(h, HEADER_BYTES) != HEADER_BYTES || memcmp(h, "DNDA", 4) != 0 ||
        h[5] != 128 || h[6] != 64 || h[7] > MAX_LEDS || rd16(h + 8) == 0) {
      Serial.printf("[anims] skipping %s (not a 128x64 .anim)\n", name.c_str());
      continue;
    }

    Entry& e = _files[_count++];
    String path = name.startsWith("/") ? name : "/anims/" + name;
    strlcpy(e.path, path.c_str(), sizeof(e.path));
    memcpy(e.title, h + 12, 32);
    e.title[32] = 0;
    if (!e.title[0]) strlcpy(e.title, name.c_str(), sizeof(e.title));
  }

  // Directory order isn't guaranteed, so sort by path (simple insertion sort).
  for (uint8_t i = 1; i < _count; i++) {
    Entry t = _files[i];
    int j = i - 1;
    while (j >= 0 && strcmp(_files[j].path, t.path) > 0) {
      _files[j + 1] = _files[j];
      j--;
    }
    _files[j + 1] = t;
  }

  Serial.printf("[anims] %u animation files, %u KB used of %u KB\n", _count,
                (unsigned)(LittleFS.usedBytes() / 1024), (unsigned)(LittleFS.totalBytes() / 1024));
}

const char* Anims::title(uint8_t i) const { return i < _count ? _files[i].title : "?"; }

void Anims::select(uint8_t i) {
  if (i >= _count) return;
  if (_current == i && _file) {
    loadFrame(0);
    return;
  }
  if (_file) _file.close();
  _current = -1;
  _file = LittleFS.open(_files[i].path, "r");
  if (!_file) return;

  uint8_t h[HEADER_BYTES];
  _file.read(h, HEADER_BYTES);
  _frames = rd16(h + 8);
  _ledCount = h[7];
  _current = i;
  loadFrame(0);
}

bool Anims::loadFrame(uint16_t n) {
  if (!_file) return false;
  uint32_t rec = 2 + _ledCount * 3 + FRAME_BYTES;
  _file.seek(HEADER_BYTES + (uint32_t)n * rec);
  uint8_t ms[2];
  if (_file.read(ms, 2) != 2) return false;
  if (_ledCount) _file.read(_leds, _ledCount * 3);
  _file.read(_bitmap, FRAME_BYTES);
  _ms = rd16(ms);
  if (_ms == 0) _ms = 100;
  _frame = n;
  _frameStart = millis();
  return true;
}

bool Anims::update() {
  if (_current < 0) return false;
  if (millis() - _frameStart < _ms) return false;
  return loadFrame((_frame + 1) % _frames);
}

void Anims::led(uint8_t i, uint8_t& r, uint8_t& g, uint8_t& b) const {
  if (i >= _ledCount) {
    r = g = b = 0;
    return;
  }
  r = _leds[i * 3];
  g = _leds[i * 3 + 1];
  b = _leds[i * 3 + 2];
}
