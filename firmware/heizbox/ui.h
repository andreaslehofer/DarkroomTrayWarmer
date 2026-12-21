// Anzeige auf dem runden Display, bedient mit drei Tastern (ab / OK / auf).
//   auf/ab: Zieltemperatur (gilt für alle Platten) ändern, halten = schnell
//   OK:     Display wecken, geänderte Zieltemperatur übernehmen, Fehler quittieren
// Die Zieltemperatur ist nur beim Ändern zu sehen, sonst nur die 4 Platten.
// Ohne Hardwarezugriff: bekommt Tastenereignisse und einen Schnappschuss des Zustands,
// zeichnet in einen Canvas und meldet Änderungen über UiActions.
#pragma once
#include <stdint.h>
#include "control_core.h"
#include "gfx.h"

enum class Key : uint8_t { Up, Down, Ok };
enum class Press : uint8_t { Short, Repeat };

struct UiChannel {
  float temp;    // NAN = ungültig
  bool plugged;  // Platte gesteckt, Kanal heizt bei Bedarf
  Fault fault;
};

struct UiSnapshot {
  UiChannel ch[NCH];
  float setpoint;      // gemeinsame Zieltemperatur
  float setpointMax;   // obere Grenze (unter der Übertemperatur)
  int displayTimeout;  // s, 0 = nie
  int brightness;      // 1..10
};

class UiActions {
 public:
  virtual ~UiActions() {}
  virtual void setSetpoint(float sp) = 0;  // für alle Platten
  virtual bool acknowledge() = 0;          // alle Fehler quittieren, true = alle gelöscht
};

class Ui {
 public:
  explicit Ui(UiActions& a) : act_(a) {}
  void handle(Key k, Press p, const UiSnapshot& s, uint32_t now);
  void render(Canvas& c, const UiSnapshot& s, uint32_t now);
  void home() { pending_ = false; }  // Display aus: nicht übernommene Änderung verwerfen
  bool pending() const { return pending_; }

 private:
  UiActions& act_;
  bool pending_ = false;  // auf/ab gedrückt, aber noch nicht mit OK übernommen
  float value_ = 0;
  uint32_t lastKey_ = 0;
  static constexpr uint32_t PENDING_MS = 15000;  // ohne OK nach 15 s verwerfen
};
