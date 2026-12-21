// Rundes 1,28"-Display GC9A01 (240x240, SPI), Versorgung über P-MOSFET schaltbar.
// Zeigt den 8-Bit-Puffer aus gfx.h ausschließlich in Rot an.
#pragma once
#include <Arduino.h>
#include "gfx.h"

namespace display {
void powerOn(uint8_t rotation, bool bgr);  // Versorgung an, Reset, Initialisierung
void powerOff();                          // Versorgung aus, Leitungen auf LOW
bool isOn();
// brightness 1..10: begrenzt den Rotwert (das Modul hat keinen Hintergrundlicht-Pin)
void show(const Canvas& c, uint8_t brightness);
}  // namespace display
