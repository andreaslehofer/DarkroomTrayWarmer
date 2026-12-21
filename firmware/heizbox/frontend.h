// Bedienung: Taster entprellen (kurz / lang / Wiederholung), Display wecken und
// nach der eingestellten Zeit abschalten, Menü zeichnen. Ohne Hardware –
// die Firmware und der Simulator verwenden denselben Code.
#pragma once
#include "ui.h"

class FrontendHw {
 public:
  virtual ~FrontendHw() {}
  virtual void displayPower(bool on) = 0;
  virtual void displayShow(const Canvas& c, int brightness) = 0;
  virtual UiSnapshot snapshot() = 0;
};

class Frontend {
 public:
  Frontend(UiActions& a, FrontendHw& hw) : ui_(a), hw_(hw) {}
  void begin(uint32_t now);  // Display nach dem Einschalten kurz zeigen
  // pressed: Up, Down, Ok – true = gedrückt. Etwa alle 5–10 ms aufrufen.
  void tick(uint32_t now, const bool pressed[3]);
  bool displayOn() const { return on_; }
  const Canvas& canvas() const { return canvas_; }

  static constexpr uint32_t DEBOUNCE_MS = 25;
  static constexpr uint32_t LONG_MS = 700;
  static constexpr uint32_t REPEAT_DELAY_MS = 500;
  static constexpr uint32_t REPEAT_MS = 120;
  static constexpr uint32_t REFRESH_MS = 250;

 private:
  struct Button {
    bool stable = false, raw = false, longSent = false, swallow = false;
    uint32_t rawSince = 0, downSince = 0, nextRepeat = 0;
  };
  void key(Key k, Press p, uint32_t now);
  void power(bool on);

  Ui ui_;
  FrontendHw& hw_;
  Canvas canvas_;
  Button btn_[3];
  bool on_ = false;
  bool needRender_ = true;
  uint32_t lastActivity_ = 0, lastRender_ = 0, lastSum_ = 0;
  int lastBright_ = -1;
};
