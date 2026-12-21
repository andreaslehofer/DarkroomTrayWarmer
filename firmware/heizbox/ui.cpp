#include "ui.h"
#include <math.h>
#include <stdio.h>
#include "grenzen.h"

// Sehr kurze Fehlerkennung statt der Temperatur
static const char* faultCode(Fault f) {
  switch (f) {
    case Fault::SensorShort: return "NTC!";
    case Fault::SensorJump: return "Wackel";
    case Fault::OverTemp: return "heiß!";
    case Fault::NoRise: return "Heizg?";
    case Fault::AdcFail: return "ADC!";
    case Fault::Timeout: return "12 h";
    default: return "";
  }
}

void Ui::handle(Key k, Press p, const UiSnapshot& s, uint32_t now) {
  lastKey_ = now;
  if (k == Key::Ok) {
    if (p != Press::Short) return;
    if (pending_) {
      act_.setSetpoint(value_);
      pending_ = false;
    } else {
      act_.acknowledge();  // löscht nur Fehler, deren Ursache weg ist
    }
    return;
  }
  if (!pending_) { value_ = s.setpoint; pending_ = true; }
  float step = p == Press::Repeat ? 1.0f : 0.5f;
  value_ += k == Key::Up ? step : -step;
  value_ = roundf(value_ * 2) / 2;
  if (value_ < SETPOINT_MIN) value_ = SETPOINT_MIN;
  if (value_ > s.setpointMax) value_ = s.setpointMax;
}

// Temperatur mit kleinem "°C" dahinter, als Ganzes zentriert
static void tempText(Canvas& c, int cx, int y, float t, const GFXfont& f, uint8_t ink) {
  char buf[16];
  fmtTemp(buf, sizeof buf, t);
  int w = Canvas::textWidth(buf, f), wu = Canvas::textWidth("°C", FONT_S);
  int x = cx - (w + 2 + wu) / 2;
  c.text(x, y, buf, f, ink);
  c.text(x + w + 2, y - (f.yAdvance * 2) / 5, "°C", FONT_S, ink == INK_FULL ? INK_DIM : ink);
}

// Die sichtbare Fläche ist ein Kreis mit 240 px Durchmesser.
void Ui::render(Canvas& c, const UiSnapshot& s, uint32_t now) {
  c.clear();
  if (pending_ && (int32_t)(now - lastKey_) > (int32_t)PENDING_MS) pending_ = false;  // vergessen

  if (pending_) {
    // Zieltemperatur nur beim Ändern; blinkt bis OK
    bool blink = (now / 400) % 2;
    c.text(120, 72, "Zieltemperatur", FONT_S, INK_DIM, Align::Center);
    tempText(c, 120, 140, value_, FONT_XL, blink ? INK_DIM : INK_FULL);
    c.text(120, 186, "OK = übernehmen", FONT_S, INK_FULL, Align::Center);
    return;
  }

  // Tabelle 2 × 2 mit den Platten 1 2 / 3 4
  c.fillRect(22, 119, 196, 2, INK_FAINT);
  c.fillRect(119, 30, 2, 180, INK_FAINT);
  for (int i = 0; i < NCH; i++) {
    const UiChannel& ch = s.ch[i];
    int cx = i % 2 ? 179 : 61;
    int y = i < 2 ? 102 : 166;
    if (ch.fault != Fault::None) {
      c.text(cx, y, faultCode(ch.fault), FONT_M, INK_FULL, Align::Center);
    } else if (!ch.plugged) {
      c.text(cx, y, "--", FONT_L, INK_FAINT, Align::Center);
    } else {
      tempText(c, cx, y, ch.temp, FONT_L, INK_FULL);
    }
  }
}
