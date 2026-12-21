// Ein Regelzyklus für alle 4 Kanäle: Messwerte auswerten, Fehler überwachen,
// PID rechnen, Leistung verteilen. Ohne Hardware – die ESP32-Tasks (control.cpp)
// und der Simulator rufen dieselben Funktionen auf.
#pragma once
#include "control_core.h"
#include "settings.h"

struct ChannelStatus {
  float temp = NAN;   // gefiltert, inkl. Offset; NAN = kein gültiger Wert
  bool plugged = false;  // Platte gesteckt (Fühler misst seit einigen Sekunden stabil)
  float runSeconds = 0;  // Heizdauer seit dem Anstecken / letzten Quittieren
  float volts = NAN;  // Rohspannung am NTC
  float output = 0;   // vom Regler gewünscht 0..1
  float duty = 0;     // nach Leistungsmanagement tatsächlich 0..1
  Fault fault = Fault::None;
};

struct SystemStatus {
  ChannelStatus ch[NCH];
  bool adcOk = false;
  float totalWatt = 0;  // aktuell im Mittel (nur für die serielle Ausgabe)
  bool powerLimited = false;
  uint32_t uptime = 0;  // s
};

class Controller {
 public:
  // Neue Spannungen der 4 NTC-Eingänge (ok = Wandler hat geantwortet), alle 250 ms
  void measure(const float volts[NCH], const bool ok[NCH], const Settings& s, float dt);
  // Regelung, jede Sekunde. Liefert den Fahrplan für die Heizungsausgänge.
  void regulate(const Settings& s, float dt, Schedule& out);
  // Fehler quittieren, ch = -1: alle. true = alles gelöscht
  bool acknowledge(int ch, const Settings& s);

  SystemStatus st;

 private:
  ChannelGuard guard_[NCH];
  Pid pid_[NCH];
};
