// Alle veränderbaren Einstellungen. Speichern im Flash: settings_store.cpp (Preferences / NVS).
#pragma once
#include <stdint.h>
#include "control_core.h"

struct Settings {
  // Geheizt wird automatisch, sobald eine Platte gesteckt ist
  float setpoint = 25;  // Zieltemperatur, gleich für alle Platten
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
  uint16_t displayTimeout = 0;  // s, 0 = nie aus. Vorerst immer an (Helligkeit testen), später z. B. 30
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
