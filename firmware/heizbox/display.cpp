#include "display.h"
#include <SPI.h>
#include "config.h"

namespace display {

static bool g_on = false;
static SPIClass& spi = SPI;
static const SPISettings SPI_CFG(40000000, MSBFIRST, SPI_MODE0);

static void cmd(uint8_t c) {
  digitalWrite(PIN_DISP_DC, LOW);
  spi.transfer(c);
  digitalWrite(PIN_DISP_DC, HIGH);
}

static void cmdData(uint8_t c, const uint8_t* d, size_t n) {
  cmd(c);
  for (size_t i = 0; i < n; i++) spi.transfer(d[i]);
}

// Initialisierung nach Herstellerbeispiel (wie Arduino_GFX / Adafruit GC9A01A)
// Format: Befehl, Anzahl Datenbytes, Daten …  (0xFF als Befehl = Ende)
static const uint8_t INIT[] = {
  0xEF, 0, 0xEB, 1, 0x14, 0xFE, 0, 0xEF, 0, 0xEB, 1, 0x14,
  0x84, 1, 0x40, 0x85, 1, 0xFF, 0x86, 1, 0xFF, 0x87, 1, 0xFF, 0x88, 1, 0x0A, 0x89, 1, 0x21,
  0x8A, 1, 0x00, 0x8B, 1, 0x80, 0x8C, 1, 0x01, 0x8D, 1, 0x01, 0x8E, 1, 0xFF, 0x8F, 1, 0xFF,
  0xB6, 2, 0x00, 0x20,
  0x3A, 1, 0x05,                       // 16 Bit pro Pixel
  0x90, 4, 0x08, 0x08, 0x08, 0x08,
  0xBD, 1, 0x06, 0xBC, 1, 0x00,
  0xFF, 3, 0x60, 0x01, 0x04,
  0xC3, 1, 0x13, 0xC4, 1, 0x13, 0xC9, 1, 0x22, 0xBE, 1, 0x11,
  0xE1, 2, 0x10, 0x0E, 0xDF, 3, 0x21, 0x0C, 0x02,
  0xF0, 6, 0x45, 0x09, 0x08, 0x08, 0x26, 0x2A,
  0xF1, 6, 0x43, 0x70, 0x72, 0x36, 0x37, 0x6F,
  0xF2, 6, 0x45, 0x09, 0x08, 0x08, 0x26, 0x2A,
  0xF3, 6, 0x43, 0x70, 0x72, 0x36, 0x37, 0x6F,
  0xED, 2, 0x1B, 0x0B, 0xAE, 1, 0x77, 0xCD, 1, 0x63,
  0x70, 9, 0x07, 0x07, 0x04, 0x0E, 0x0F, 0x09, 0x07, 0x08, 0x03,
  0xE8, 1, 0x34,
  0x62, 12, 0x18, 0x0D, 0x71, 0xED, 0x70, 0x70, 0x18, 0x0F, 0x71, 0xEF, 0x70, 0x70,
  0x63, 12, 0x18, 0x11, 0x71, 0xF1, 0x70, 0x70, 0x18, 0x13, 0x71, 0xF3, 0x70, 0x70,
  0x64, 7, 0x28, 0x29, 0xF1, 0x01, 0xF1, 0x00, 0x07,
  0x66, 10, 0x3C, 0x00, 0xCD, 0x67, 0x45, 0x45, 0x10, 0x00, 0x00, 0x00,
  0x67, 10, 0x00, 0x3C, 0x00, 0x00, 0x00, 0x01, 0x54, 0x10, 0x32, 0x98,
  0x74, 7, 0x10, 0x85, 0x80, 0x00, 0x00, 0x4E, 0x00,
  0x98, 2, 0x3E, 0x07,
  0x35, 0,                             // Tearing Effect an
  0x21, 0,                             // Invertierung an (IPS-Panel)
  0xFF,
};

static void releasePins() {
  // Ohne Versorgung dürfen die Signalleitungen nicht HIGH sein,
  // sonst wird das Modul über die Schutzdioden doch versorgt.
  const uint8_t pins[] = {PIN_DISP_RST, PIN_DISP_DC, PIN_DISP_CS, PIN_DISP_MOSI, PIN_DISP_SCK};
  for (uint8_t p : pins) {
    pinMode(p, OUTPUT);
    digitalWrite(p, LOW);
  }
}

void powerOn(uint8_t rotation, bool bgr) {
  if (g_on) return;
  pinMode(PIN_DISP_EN, OUTPUT);
  digitalWrite(PIN_DISP_EN, LOW);  // Versorgung an
  delay(20);
  pinMode(PIN_DISP_CS, OUTPUT);
  digitalWrite(PIN_DISP_CS, HIGH);
  pinMode(PIN_DISP_DC, OUTPUT);
  digitalWrite(PIN_DISP_DC, HIGH);
  pinMode(PIN_DISP_RST, OUTPUT);
  digitalWrite(PIN_DISP_RST, LOW);
  delay(10);
  digitalWrite(PIN_DISP_RST, HIGH);
  delay(120);

  spi.begin(PIN_DISP_SCK, -1, PIN_DISP_MOSI, -1);  // kein MISO: D12 ist ein Taster
  spi.beginTransaction(SPI_CFG);
  digitalWrite(PIN_DISP_CS, LOW);
  const uint8_t* p = INIT;
  while (*p != 0xFF) {
    uint8_t c = *p++, n = *p++;
    cmdData(c, p, n);
    p += n;
  }
  static const uint8_t MADCTL[4] = {0x00, 0x60, 0xC0, 0xA0};
  uint8_t mad = MADCTL[rotation & 3] | (bgr ? 0x08 : 0x00);
  cmdData(0x36, &mad, 1);
  cmd(0x11);  // Sleep out
  digitalWrite(PIN_DISP_CS, HIGH);
  spi.endTransaction();
  delay(120);

  // Bildspeicher löschen, bevor das Bild eingeschaltet wird (sonst kurz Zufallsmuster)
  spi.beginTransaction(SPI_CFG);
  digitalWrite(PIN_DISP_CS, LOW);
  uint8_t win[4] = {0, 0, 0, 239};
  cmdData(0x2A, win, 4);
  cmdData(0x2B, win, 4);
  cmd(0x2C);
  static const uint8_t zeros[480] = {0};
  for (int y = 0; y < 240; y++) spi.writeBytes(zeros, sizeof zeros);
  cmd(0x29);  // Display an
  digitalWrite(PIN_DISP_CS, HIGH);
  spi.endTransaction();
  g_on = true;
}

void powerOff() {
  if (g_on) {
    spi.end();
  }
  releasePins();
  pinMode(PIN_DISP_EN, OUTPUT);
  digitalWrite(PIN_DISP_EN, HIGH);  // Versorgung aus
  g_on = false;
}

bool isOn() { return g_on; }

void show(const Canvas& c, uint8_t brightness) {
  if (!g_on) return;
  // Helligkeit -> größter Rotwert (5 Bit), quadratisch für gleichmäßige Stufen
  if (brightness < 1) brightness = 1;
  if (brightness > 10) brightness = 10;
  uint32_t maxR = (31u * brightness * brightness + 50) / 100;
  if (maxR < 1) maxR = 1;
  // Umrechnungstabelle Helligkeit 0..255 -> RGB565 (nur Rot)
  uint16_t lut[256];
  for (int v = 0; v < 256; v++) {
    uint32_t r = (v * maxR + 127) / 255;
    if (v > 0 && r == 0) r = 1;
    uint16_t px = (uint16_t)(r << 11);
    lut[v] = (uint16_t)((px >> 8) | (px << 8));  // Byte-Reihenfolge fürs SPI
  }
  static uint16_t line[Canvas::W];
  spi.beginTransaction(SPI_CFG);
  digitalWrite(PIN_DISP_CS, LOW);
  uint8_t win[4] = {0, 0, 0, 239};
  cmdData(0x2A, win, 4);
  cmdData(0x2B, win, 4);
  cmd(0x2C);
  for (int y = 0; y < Canvas::H; y++) {
    const uint8_t* src = c.buf + y * Canvas::W;
    for (int x = 0; x < Canvas::W; x++) line[x] = lut[src[x]];
    spi.writeBytes((const uint8_t*)line, sizeof line);
  }
  digitalWrite(PIN_DISP_CS, HIGH);
  spi.endTransaction();
}

}  // namespace display
