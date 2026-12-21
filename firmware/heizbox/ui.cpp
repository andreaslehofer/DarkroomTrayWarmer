#include "ui.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "grenzen.h"

static const int TIMEOUTS[] = {10, 20, 30, 60, 120, 300, 0};
static const int NTIMEOUTS = sizeof(TIMEOUTS) / sizeof(TIMEOUTS[0]);

// Sehr kurze Fehlerkennung für die Hauptanzeige
static const char* faultCode(Fault f) {
  switch (f) {
    case Fault::SensorOpen: return "offen";
    case Fault::SensorShort: return "kurz";
    case Fault::SensorJump: return "Wackel";
    case Fault::OverTemp: return "Übert.";
    case Fault::NoRise: return "Heizg?";
    case Fault::AdcFail: return "ADC";
    default: return "";
  }
}

static void fmtDec(char* out, int n, const char* prefix, float v, const char* suffix) {
  char t[12];
  fmtTemp(t, sizeof t, v);
  snprintf(out, n, "%s%s%s", prefix, t, suffix);
}

static int timeoutIndex(int s) {
  for (int i = 0; i < NTIMEOUTS; i++)
    if (TIMEOUTS[i] == s) return i;
  return 2;
}

// ------------------------------------------------------------ Menüeinträge
int Ui::buildItems(const UiSnapshot& s, Item* it) const {
  int n = 0;
  if (screen_ == Screen::Channel) {
    it[n++] = Item::Setpoint;
    it[n++] = Item::Enable;
    it[n++] = Item::MaxPower;
    if (s.ch[selCh_].fault != Fault::None) it[n++] = Item::AckChannel;
    it[n++] = Item::Back;
  } else {
    it[n++] = Item::OverTemp;
    it[n++] = Item::Brightness;
    it[n++] = Item::Timeout;
    it[n++] = Item::AckAll;
    it[n++] = Item::About;
    it[n++] = Item::Back;
  }
  return n;
}

void Ui::itemLabel(Item it, const UiSnapshot& s, char* out, int n) const {
  const UiChannel& c = s.ch[selCh_];
  switch (it) {
    case Item::Setpoint: fmtDec(out, n, "Soll ", c.setpoint, "°C"); break;
    case Item::Enable: snprintf(out, n, "Heizen: %s", c.enabled ? "an" : "aus"); break;
    case Item::MaxPower: snprintf(out, n, "Leistung %d %%", (int)lroundf(c.maxPower * 100)); break;
    case Item::AckChannel: snprintf(out, n, "Quittieren"); break;
    case Item::Back: snprintf(out, n, "Zurück"); break;
    case Item::OverTemp: snprintf(out, n, "Übertemp. %d°C", (int)lroundf(s.overTemp)); break;
    case Item::Brightness: snprintf(out, n, "Helligkeit %d", s.brightness); break;
    case Item::Timeout:
      if (s.displayTimeout == 0) snprintf(out, n, "Display: immer an");
      else snprintf(out, n, "Display aus %d s", s.displayTimeout);
      break;
    case Item::AckAll: snprintf(out, n, "Alle quittieren"); break;
    case Item::About: snprintf(out, n, "Info"); break;
  }
}

// ------------------------------------------------------------ Bearbeiten
void Ui::startEdit(Item it, const UiSnapshot& s) {
  editItem_ = it;
  editReturn_ = screen_;
  const UiChannel& c = s.ch[selCh_];
  switch (it) {
    case Item::Setpoint:
      editVal_ = c.setpoint; editMin_ = SETPOINT_MIN; editMax_ = fminf(SETPOINT_MAX, s.overTemp - OVERTEMP_GAP); editStep_ = 0.5f;
      break;
    case Item::MaxPower:
      editVal_ = roundf(c.maxPower * 10) * 10; editMin_ = 10; editMax_ = 100; editStep_ = 10;
      break;
    case Item::OverTemp:
      editVal_ = roundf(s.overTemp); editMin_ = OVERTEMP_MIN; editMax_ = OVERTEMP_MAX; editStep_ = 1;
      break;
    case Item::Brightness:
      editVal_ = s.brightness; editMin_ = 1; editMax_ = 10; editStep_ = 1;
      break;
    case Item::Timeout:
      editVal_ = timeoutIndex(s.displayTimeout); editMin_ = 0; editMax_ = NTIMEOUTS - 1; editStep_ = 1;
      break;
    default: return;
  }
  screen_ = Screen::Edit;
}

void Ui::editStep(int dir, bool fast) {
  float st = editStep_ * (fast && editStep_ < 1 ? 2 : 1);
  editVal_ += dir * st;
  if (editVal_ < editMin_) editVal_ = editMin_;
  if (editVal_ > editMax_) editVal_ = editMax_;
}

void Ui::commitEdit() {
  switch (editItem_) {
    case Item::Setpoint: act_.setSetpoint(selCh_, editVal_); break;
    case Item::MaxPower: act_.setMaxPower(selCh_, editVal_ / 100.0f); break;
    case Item::OverTemp: act_.setOverTemp(editVal_); break;
    case Item::Brightness: act_.setBrightness((int)editVal_); break;
    case Item::Timeout: act_.setDisplayTimeout(TIMEOUTS[(int)editVal_]); break;
    default: break;
  }
}

void Ui::toast(const char* msg, uint32_t now) {
  toastMsg_ = msg;
  toastUntil_ = now + 2500;
}

// ------------------------------------------------------------ Tasten
void Ui::handle(Key k, Press p, const UiSnapshot& s, uint32_t now) {
  if (toastMsg_ && (int32_t)(now - toastUntil_) < 0) {
    toastMsg_ = nullptr;  // Taste schließt die Meldung
    if (k == Key::Ok) return;
  }
  Item items[8];
  switch (screen_) {
    case Screen::Main:
      if (p == Press::Repeat) return;
      if (k == Key::Up) selCh_ = (selCh_ + NCH - 1) % NCH;
      else if (k == Key::Down) selCh_ = (selCh_ + 1) % NCH;
      else if (p == Press::Long) { screen_ = Screen::System; selItem_ = 0; }
      else { screen_ = Screen::Channel; selItem_ = 0; }
      break;

    case Screen::Channel:
    case Screen::System: {
      int n = buildItems(s, items);
      if (selItem_ >= n) selItem_ = n - 1;
      if (p == Press::Repeat && k == Key::Ok) return;
      if (k == Key::Up) { if (selItem_ > 0) selItem_--; }
      else if (k == Key::Down) { if (selItem_ < n - 1) selItem_++; }
      else if (p == Press::Long) screen_ = Screen::Main;
      else {
        Item it = items[selItem_];
        switch (it) {
          case Item::Enable: act_.setEnabled(selCh_, !s.ch[selCh_].enabled); break;
          case Item::AckChannel:
            toast(act_.acknowledge(selCh_) ? "Quittiert" : "Ursache besteht noch", now);
            break;
          case Item::AckAll:
            toast(act_.acknowledge(-1) ? "Alle quittiert" : "Ursache besteht noch", now);
            break;
          case Item::About: screen_ = Screen::Info; break;
          case Item::Back: screen_ = Screen::Main; break;
          default: startEdit(it, s); break;
        }
      }
      break;
    }

    case Screen::Edit:
      if (k == Key::Up) editStep(+1, p == Press::Repeat);
      else if (k == Key::Down) editStep(-1, p == Press::Repeat);
      else if (p == Press::Long) screen_ = editReturn_;  // abbrechen
      else if (p == Press::Short) { commitEdit(); screen_ = editReturn_; }
      break;

    case Screen::Info:
      if (k == Key::Ok && p != Press::Repeat) screen_ = Screen::System;
      break;
  }
}

// ------------------------------------------------------------ Zeichnen
// Die sichtbare Fläche ist ein Kreis mit 240 px Durchmesser.
void Ui::renderMain(Canvas& c, const UiSnapshot& s) {
  char buf[40];
  // Kopfzeile: Netz und Gesamtleistung
  snprintf(buf, sizeof buf, "%d W%s", (int)lroundf(s.totalWatt), s.powerLimited ? " (Limit)" : "");
  c.text(120, 42, buf, FONT_S, INK_DIM, Align::Center);

  for (int i = 0; i < NCH; i++) {
    const UiChannel& ch = s.ch[i];
    int y = 86 + i * 38;  // Grundlinie der Temperatur
    bool sel = i == selCh_;
    bool err = ch.enabled && ch.fault != Fault::None;

    // Kanalnummer, ausgewählt mit Ring
    snprintf(buf, sizeof buf, "%d", i + 1);
    if (sel) c.ring(46, y - 9, 13, 2, INK_FULL);
    c.text(46, y - 2, buf, FONT_M, sel ? INK_FULL : INK_DIM, Align::Center);

    // Isttemperatur
    fmtTemp(buf, sizeof buf, ch.temp);
    c.text(150, y, buf, FONT_L, ch.enabled ? INK_FULL : INK_DIM, Align::Right);

    // rechts: Sollwert und Zustand
    const char* l2;
    char p[12];
    if (err) l2 = "FEHLER";
    else if (!ch.enabled) l2 = "aus";
    else { snprintf(p, sizeof p, "%d %%", (int)lroundf(ch.duty * 100)); l2 = p; }
    if (err) c.text(158, y - 16, faultCode(ch.fault), FONT_S, INK_FULL);
    else if (ch.enabled) { fmtTemp(buf, sizeof buf, ch.setpoint); c.text(158, y - 16, buf, FONT_S, INK_DIM); }
    c.text(158, y, l2, FONT_S, err ? INK_FULL : INK_DIM);
  }
}

static void triangle(Canvas& c, int cx, int cy, bool up, uint8_t v) {
  for (int i = 0; i < 5; i++) {
    int y = up ? cy - 2 + i : cy + 2 - i;
    c.fillRect(cx - i, y, 2 * i + 1, 1, v);
  }
}

void Ui::renderMenu(Canvas& c, const UiSnapshot& s) {
  char buf[40], t[12];
  if (screen_ == Screen::Channel) {
    const UiChannel& ch = s.ch[selCh_];
    snprintf(buf, sizeof buf, "Kanal %d", selCh_ + 1);
    c.text(120, 54, buf, FONT_M, INK_FULL, Align::Center);
    fmtTemp(t, sizeof t, ch.temp);
    if (ch.enabled && ch.fault != Fault::None) snprintf(buf, sizeof buf, "%s°C  %s", t, faultShort(ch.fault));
    else snprintf(buf, sizeof buf, "%s°C  %d %%", t, (int)lroundf(ch.duty * 100));
    c.text(120, 76, buf, FONT_S, INK_DIM, Align::Center);
  } else {
    c.text(120, 62, "Einstellungen", FONT_M, INK_FULL, Align::Center);
  }

  Item items[8];
  int n = buildItems(s, items);
  if (selItem_ >= n) selItem_ = n - 1;
  // Fenster mit 3 Zeilen, Auswahl möglichst in der Mitte
  int first = selItem_ - 1;
  if (first > n - 3) first = n - 3;
  if (first < 0) first = 0;
  for (int r = 0; r < 3 && first + r < n; r++) {
    int idx = first + r;
    int y = 120 + r * 36;
    itemLabel(items[idx], s, buf, sizeof buf);
    bool sel = idx == selItem_;
    int w = c.text(120, y, buf, FONT_M, sel ? INK_FULL : INK_DIM, Align::Center);
    if (sel) c.rect(120 - w / 2 - 10, y - 24, w + 20, 32, INK_DIM);
  }
  if (first > 0) triangle(c, 120, 90, true, INK_DIM);
  if (first + 3 < n) triangle(c, 120, 206, false, INK_DIM);
}

void Ui::renderEdit(Canvas& c) {
  char buf[40];
  const char* title = "";
  const char* unit = "";
  switch (editItem_) {
    case Item::Setpoint: title = "Sollwert"; unit = "°C"; break;
    case Item::MaxPower: title = "Max. Leistung"; unit = "%"; break;
    case Item::OverTemp: title = "Übertemperatur"; unit = "°C"; break;
    case Item::Brightness: title = "Helligkeit"; break;
    case Item::Timeout: title = "Display aus nach"; break;
    default: break;
  }
  if (editItem_ == Item::Setpoint || editItem_ == Item::MaxPower) {
    snprintf(buf, sizeof buf, "%s Kanal %d", title, selCh_ + 1);
    c.text(120, 66, buf, FONT_S, INK_DIM, Align::Center);
  } else {
    c.text(120, 66, title, FONT_S, INK_DIM, Align::Center);
  }

  if (editItem_ == Item::Setpoint) fmtTemp(buf, sizeof buf, editVal_);
  else if (editItem_ == Item::Timeout) {
    int t = TIMEOUTS[(int)editVal_];
    if (t == 0) snprintf(buf, sizeof buf, "nie");
    else snprintf(buf, sizeof buf, "%d", t);
    unit = t == 0 ? "" : "s";
  } else snprintf(buf, sizeof buf, "%d", (int)lroundf(editVal_));
  c.text(120, 146, buf, FONT_XL, INK_FULL, Align::Center);
  c.text(120, 178, unit, FONT_M, INK_DIM, Align::Center);
  c.text(120, 206, "OK = speichern", FONT_S, INK_FAINT, Align::Center);
}

void Ui::renderInfo(Canvas& c, const UiSnapshot& s) {
  char buf[48];
  c.text(120, 56, "Info", FONT_M, INK_FULL, Align::Center);
  snprintf(buf, sizeof buf, "Firmware %s", s.version);
  c.text(120, 90, buf, FONT_S, INK_DIM, Align::Center);
  snprintf(buf, sizeof buf, "Netzteil nutzbar %d W", (int)lroundf(s.budgetWatt));
  c.text(120, 116, buf, FONT_S, INK_DIM, Align::Center);
  snprintf(buf, sizeof buf, "max. %d Platten gleichzeitig", s.maxConcurrent);
  c.text(120, 140, buf, FONT_S, INK_DIM, Align::Center);
  snprintf(buf, sizeof buf, "Laufzeit %lu:%02lu h", (unsigned long)(s.uptime / 3600),
           (unsigned long)(s.uptime / 60 % 60));
  c.text(120, 164, buf, FONT_S, INK_DIM, Align::Center);
  c.text(120, 200, "OK = zurück", FONT_S, INK_FAINT, Align::Center);
}

void Ui::render(Canvas& c, const UiSnapshot& s, uint32_t now) {
  c.clear();
  switch (screen_) {
    case Screen::Main: renderMain(c, s); break;
    case Screen::Channel:
    case Screen::System: renderMenu(c, s); break;
    case Screen::Edit: renderEdit(c); break;
    case Screen::Info: renderInfo(c, s); break;
  }
  if (toastMsg_) {
    if ((int32_t)(now - toastUntil_) >= 0) toastMsg_ = nullptr;
    else {
      int w = Canvas::textWidth(toastMsg_, FONT_S) + 24;
      c.fillRect(120 - w / 2, 100, w, 40, 0);
      c.rect(120 - w / 2, 100, w, 40, INK_FULL);
      c.text(120, 126, toastMsg_, FONT_S, INK_FULL, Align::Center);
    }
  }
}
