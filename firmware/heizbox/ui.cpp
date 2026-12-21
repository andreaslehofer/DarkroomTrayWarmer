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

void Ui::handle(Key k, Press p, const UiSnapshot& s, uint32_t) {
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

// Die sichtbare Fläche ist ein Kreis mit 240 px Durchmesser.
void Ui::render(Canvas& c, const UiSnapshot& s, uint32_t now) {
  char buf[16];
  c.clear();

  // Zieltemperatur, groß in der Mitte oben
  bool blink = pending_ && (now / 400) % 2;
  c.text(120, 44, pending_ ? "OK = übernehmen" : "Ziel", FONT_S, pending_ ? INK_FULL : INK_FAINT, Align::Center);
  fmtTemp(buf, sizeof buf, pending_ ? value_ : s.setpoint);
  int w = c.text(116, 104, buf, FONT_XL, blink ? INK_DIM : INK_FULL, Align::Center);
  c.text(116 + w / 2 + 2, 82, "°C", FONT_S, INK_DIM);

  // 4 Platten im Quadrat
  for (int i = 0; i < NCH; i++) {
    const UiChannel& ch = s.ch[i];
    int cx = i % 2 ? 166 : 74;
    int y = i < 2 ? 160 : 200;
    snprintf(buf, sizeof buf, "%d", i + 1);
    c.text(cx - 40, y, buf, FONT_S, INK_FAINT, Align::Center);
    if (ch.fault != Fault::None) {
      c.text(cx + 8, y, faultCode(ch.fault), FONT_M, INK_FULL, Align::Center);
    } else if (!ch.plugged) {
      c.text(cx + 8, y, "--", FONT_M, INK_FAINT, Align::Center);
    } else {
      fmtTemp(buf, sizeof buf, ch.temp);
      c.text(cx + 8, y, buf, FONT_M, INK_FULL, Align::Center);
    }
  }
}
