// Alle veränderbaren Einstellungen. Speichern im Flash: settings_store.cpp (Preferences / NVS).
#pragma once
#include <stdint.h>
#include "control_core.h"

struct Settings {
  // Kanäle
  float setpoint[NCH] = {25, 25, 25, 25};
  bool enabled[NCH] = {false, false, false, false};
  float maxPower[NCH] = {1, 1, 1, 1};  // 0,1 … 1 (Leistungsbegrenzung je Platte)
  float offset[NCH] = {0, 0, 0, 0};    // Kalibrierung, K

  // Regelung und Sicherheit
  PidParams pid;
  GuardParams guard;
  NtcParams ntc;

  // Leistungsmanagement
  float psuWatt = 350;     // Mean Well UHP-350-24
  float budgetPct = 95;    // davon nutzbar
  float heaterWatt = 70;   // je Platte (8,2 Ohm an 24 V)

  // Display
  uint8_t brightness = 4;      // 1 … 10
  uint16_t displayTimeout = 30;  // s, 0 = nie aus
  uint8_t rotation = 0;        // 0 … 3
  bool bgr = true;             // Farbreihenfolge des Panels (rot erscheint blau -> umschalten)

  // Gleichzeitig erlaubte Platten aus dem Netzteilbudget
  int maxConcurrent() const;
  // Werte in gültige Bereiche bringen
  void sanitize();
};

// settings_store.cpp (nur ESP32)
void settingsLoad(Settings& s);
void settingsSave(const Settings& s);
void settingsFactoryReset();
