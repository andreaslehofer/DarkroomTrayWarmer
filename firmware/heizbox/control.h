// Messung, Regelung und Heizungsansteuerung in eigenen FreeRTOS-Tasks.
// Alle Zugriffe auf Einstellungen und Status laufen über lock()/unlock().
#pragma once
#include <Arduino.h>
#include "controller.h"

namespace control {
void begin();  // Pins sicher schalten, Einstellungen laden, Tasks starten

void lock();
void unlock();

// Zugriff nur zwischen lock() und unlock()
Settings& settings();
const SystemStatus& status();

// Bequeme Kopien (sperren selbst)
Settings settingsCopy();
SystemStatus statusCopy();

// Änderungen (sperren selbst); speichern verzögert im Flash
void setSetpoint(int ch, float sp);
void setEnabled(int ch, bool en);
void setMaxPower(int ch, float frac);
bool acknowledge(int ch);  // ch = -1: alle. true = alle Fehler gelöscht
void markDirty();          // nach direkter Änderung an settings()
void saveIfDue();          // aus loop() aufrufen
}  // namespace control
