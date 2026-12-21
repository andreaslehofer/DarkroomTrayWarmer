#include "frontend.h"

static const Key KEYS[3] = {Key::Up, Key::Down, Key::Ok};

void Frontend::power(bool on) {
  if (on == on_) return;
  on_ = on;
  hw_.displayPower(on);
  if (on) { lastSum_ = 0; needRender_ = true; }
  else ui_.home();
}

void Frontend::begin(uint32_t now) {
  lastActivity_ = now;
  power(true);
}

void Frontend::key(Key k, Press p, uint32_t now) {
  ui_.handle(k, p, hw_.snapshot(), now);
  needRender_ = true;
}

void Frontend::tick(uint32_t now, const bool pressed[3]) {
  // ---- Taster
  for (int i = 0; i < 3; i++) {
    Button& b = btn_[i];
    Key k = KEYS[i];
    bool r = pressed[i];
    if (r != b.raw) { b.raw = r; b.rawSince = now; }
    if (r != b.stable && (int32_t)(now - b.rawSince) >= (int32_t)DEBOUNCE_MS) {
      b.stable = r;
      lastActivity_ = now;
      if (r) {  // gedrückt
        b.downSince = now;
        b.longSent = false;
        b.nextRepeat = now + REPEAT_DELAY_MS;
        if (!on_) {  // erster Druck weckt nur das Display
          b.swallow = true;
          power(true);
          continue;
        }
        b.swallow = false;
        if (k != Key::Ok) key(k, Press::Short, now);  // auf/ab sofort
      } else {  // losgelassen
        if (!b.swallow && k == Key::Ok && !b.longSent) key(Key::Ok, Press::Short, now);
        b.swallow = false;
      }
    }
    if (b.stable && !b.swallow) {
      lastActivity_ = now;
      if (k == Key::Ok) {
        if (!b.longSent && (int32_t)(now - b.downSince) >= (int32_t)LONG_MS) { b.longSent = true; key(Key::Ok, Press::Long, now); }
      } else if ((int32_t)(now - b.nextRepeat) >= 0) {
        b.nextRepeat = now + REPEAT_MS;
        key(k, Press::Repeat, now);
      }
    }
  }

  // ---- Display
  UiSnapshot s = hw_.snapshot();
  bool anyDown = btn_[0].stable || btn_[1].stable || btn_[2].stable;
  if (on_ && !anyDown && s.displayTimeout > 0 && (int32_t)(now - lastActivity_) > (int32_t)s.displayTimeout * 1000) {
    power(false);
    return;
  }
  if (!on_) return;
  if (!needRender_ && (int32_t)(now - lastRender_) < (int32_t)REFRESH_MS) return;
  needRender_ = false;
  lastRender_ = now;
  ui_.render(canvas_, s, now);
  uint32_t sum = canvas_.checksum();
  if (sum != lastSum_ || s.brightness != lastBright_) {
    hw_.displayShow(canvas_, s.brightness);
    lastSum_ = sum;
    lastBright_ = s.brightness;
  }
}
