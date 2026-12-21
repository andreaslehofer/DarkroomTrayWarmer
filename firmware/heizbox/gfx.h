// Einfache Grafik auf einem 8-Bit-Helligkeitspuffer (nur eine Farbe: Rot).
// Ohne Hardwarezugriff, läuft auch im PC-Test.
#pragma once
#include <stdint.h>

#ifndef PROGMEM
#define PROGMEM
#endif

typedef struct {
  uint16_t bitmapOffset;
  uint8_t width;
  uint8_t height;
  uint8_t xAdvance;
  int8_t xOffset;
  int8_t yOffset;
} GFXglyph;

typedef struct {
  uint8_t* bitmap;
  GFXglyph* glyph;
  uint16_t first;
  uint16_t last;
  uint8_t yAdvance;
} GFXfont;

extern const GFXfont& FONT_S;   // FreeSans 9 pt
extern const GFXfont& FONT_M;   // FreeSans Bold 12 pt
extern const GFXfont& FONT_L;   // FreeSans Bold 18 pt
extern const GFXfont& FONT_XL;  // FreeSans Bold 28 pt

enum class Align : uint8_t { Left, Center, Right };

// Helligkeitsstufen
constexpr uint8_t INK_FULL = 255;
constexpr uint8_t INK_DIM = 110;
constexpr uint8_t INK_FAINT = 50;

class Canvas {
 public:
  static constexpr int W = 240, H = 240;
  uint8_t buf[W * H];

  void clear() { for (int i = 0; i < W * H; i++) buf[i] = 0; }
  void pixel(int x, int y, uint8_t v) {
    if ((unsigned)x < (unsigned)W && (unsigned)y < (unsigned)H) buf[y * W + x] = v;
  }
  void fillRect(int x, int y, int w, int h, uint8_t v);
  void rect(int x, int y, int w, int h, uint8_t v);
  void fillCircle(int cx, int cy, int r, uint8_t v);
  void ring(int cx, int cy, int r, int thickness, uint8_t v);
  // Text in UTF-8 (Latin-1-Zeichen). y = Grundlinie. Gibt die Breite zurück.
  int text(int x, int y, const char* s, const GFXfont& f, uint8_t v, Align a = Align::Left);
  static int textWidth(const char* s, const GFXfont& f);
  uint32_t checksum() const;
};

// Formatiert eine Temperatur mit Dezimalkomma, z. B. "24,8". NAN -> "--,-"
void fmtTemp(char* out, int n, float t);
