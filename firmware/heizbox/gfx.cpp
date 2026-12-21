#include "gfx.h"
#include <math.h>
#include <stdio.h>
#include "font_s.h"
#include "font_m.h"
#include "font_l.h"
#include "font_xl.h"

const GFXfont& FONT_S = FreeSans9pt8b;
const GFXfont& FONT_M = FreeSansBold12pt8b;
const GFXfont& FONT_L = FreeSansBold18pt8b;
const GFXfont& FONT_XL = FreeSansBold28pt8b;

void Canvas::fillRect(int x, int y, int w, int h, uint8_t v) {
  int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y;
  int x1 = x + w > W ? W : x + w, y1 = y + h > H ? H : y + h;
  for (int yy = y0; yy < y1; yy++)
    for (int xx = x0; xx < x1; xx++) buf[yy * W + xx] = v;
}

void Canvas::rect(int x, int y, int w, int h, uint8_t v) {
  fillRect(x, y, w, 1, v);
  fillRect(x, y + h - 1, w, 1, v);
  fillRect(x, y, 1, h, v);
  fillRect(x + w - 1, y, 1, h, v);
}

void Canvas::fillCircle(int cx, int cy, int r, uint8_t v) {
  for (int dy = -r; dy <= r; dy++) {
    int dx = (int)sqrtf((float)(r * r - dy * dy) + 0.25f);
    fillRect(cx - dx, cy + dy, 2 * dx + 1, 1, v);
  }
}

void Canvas::ring(int cx, int cy, int r, int t, uint8_t v) {
  float ro = r + 0.5f, ri = r - t + 0.5f;
  for (int dy = -r - 1; dy <= r + 1; dy++)
    for (int dx = -r - 1; dx <= r + 1; dx++) {
      float d = sqrtf((float)(dx * dx + dy * dy));
      if (d <= ro && d > ri) pixel(cx + dx, cy + dy, v);
    }
}

// UTF-8 -> Latin-1, unbekannte Zeichen werden '?'
static const char* nextChar(const char* s, uint16_t& c) {
  uint8_t b = (uint8_t)*s++;
  if (b < 0x80) { c = b; return s; }
  if ((b & 0xE0) == 0xC0 && (*s & 0xC0) == 0x80) {
    c = ((b & 0x1F) << 6) | (*s++ & 0x3F);
    if (c > 0xFF) c = '?';
    return s;
  }
  // längere Sequenzen überspringen
  while ((*s & 0xC0) == 0x80) s++;
  c = '?';
  return s;
}

// Gradzeichen ohne den breiten Leerraum der Schrift, damit "°C" zusammensteht
static int advance(const GFXfont& f, uint16_t c) {
  const GFXglyph& g = f.glyph[c - f.first];
  if (c == 0xB0) return g.xOffset + g.width + 2;
  return g.xAdvance;
}

int Canvas::textWidth(const char* s, const GFXfont& f) {
  int w = 0;
  while (*s) {
    uint16_t c;
    s = nextChar(s, c);
    if (c < f.first || c > f.last) continue;
    w += advance(f, c);
  }
  return w;
}

int Canvas::text(int x, int y, const char* s, const GFXfont& f, uint8_t v, Align a) {
  int w = textWidth(s, f);
  if (a == Align::Center) x -= w / 2;
  else if (a == Align::Right) x -= w;
  while (*s) {
    uint16_t c;
    s = nextChar(s, c);
    if (c < f.first || c > f.last) continue;
    const GFXglyph& g = f.glyph[c - f.first];
    const uint8_t* bm = f.bitmap + g.bitmapOffset;
    uint8_t bits = 0, bit = 0;
    for (int yy = 0; yy < g.height; yy++)
      for (int xx = 0; xx < g.width; xx++) {
        if (!(bit++ & 7)) bits = *bm++;
        if (bits & 0x80) pixel(x + g.xOffset + xx, y + g.yOffset + yy, v);
        bits <<= 1;
      }
    x += advance(f, c);
  }
  return w;
}

uint32_t Canvas::checksum() const {
  uint32_t h = 2166136261u;
  for (int i = 0; i < W * H; i++) h = (h ^ buf[i]) * 16777619u;
  return h;
}

void fmtTemp(char* out, int n, float t) {
  if (isnan(t)) { snprintf(out, n, "--,-"); return; }
  snprintf(out, n, "%.1f", t);
  for (char* p = out; *p; p++)
    if (*p == '.') *p = ',';
}
