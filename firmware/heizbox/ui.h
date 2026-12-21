// Menü auf dem runden Display, bedient mit drei Tastern (auf / ab / OK).
// Ohne Hardwarezugriff: bekommt Tastenereignisse und einen Schnappschuss des Zustands,
// zeichnet in einen Canvas und meldet Änderungen über UiActions.
#pragma once
#include <stdint.h>
#include "control_core.h"
#include "gfx.h"

enum class Key : uint8_t { Up, Down, Ok };
enum class Press : uint8_t { Short, Long, Repeat };

struct UiChannel {
  float temp;       // NAN = ungültig
  float setpoint;
  float duty;       // 0..1 tatsächlich
  float maxPower;   // 0.1..1
  bool enabled;
  Fault fault;
};

struct UiSnapshot {
  UiChannel ch[NCH];
  float totalWatt;
  bool powerLimited;
  float overTemp;
  int brightness;      // 1..10
  int displayTimeout;  // s, 0 = nie
  float budgetWatt;    // nutzbare Netzteilleistung
  int maxConcurrent;   // so viele Platten dürfen gleichzeitig heizen
  uint32_t uptime;     // s
  const char* version;
};

class UiActions {
 public:
  virtual ~UiActions() {}
  virtual void setSetpoint(int ch, float sp) = 0;
  virtual void setEnabled(int ch, bool en) = 0;
  virtual void setMaxPower(int ch, float frac) = 0;
  virtual bool acknowledge(int ch) = 0;  // -1 = alle
  virtual void setOverTemp(float t) = 0;
  virtual void setBrightness(int b) = 0;
  virtual void setDisplayTimeout(int s) = 0;
};

class Ui {
 public:
  explicit Ui(UiActions& a) : act_(a) {}
  void handle(Key k, Press p, const UiSnapshot& s, uint32_t now);
  void render(Canvas& c, const UiSnapshot& s, uint32_t now);
  void home() { screen_ = Screen::Main; }

 private:
  enum class Screen : uint8_t { Main, Channel, System, Edit, Info };
  enum class Item : uint8_t {
    Setpoint, Enable, MaxPower, AckChannel, Back,
    OverTemp, Brightness, Timeout, AckAll, About,
  };

  int buildItems(const UiSnapshot& s, Item* items) const;
  void itemLabel(Item it, const UiSnapshot& s, char* out, int n) const;
  void startEdit(Item it, const UiSnapshot& s);
  void commitEdit();
  void editStep(int dir, bool fast);
  void toast(const char* msg, uint32_t now);
  void renderMain(Canvas& c, const UiSnapshot& s);
  void renderMenu(Canvas& c, const UiSnapshot& s);
  void renderEdit(Canvas& c);
  void renderInfo(Canvas& c, const UiSnapshot& s);

  UiActions& act_;
  Screen screen_ = Screen::Main;
  Screen editReturn_ = Screen::Main;
  int selCh_ = 0;     // ausgewählter Kanal
  int selItem_ = 0;   // Menüzeile
  Item editItem_ = Item::Setpoint;
  float editVal_ = 0, editMin_ = 0, editMax_ = 0, editStep_ = 1;
  const char* toastMsg_ = nullptr;
  uint32_t toastUntil_ = 0;
};
