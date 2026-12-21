// Grenzen der Einstellungen (ohne Hardwarebezug, auch für Simulator und Tests)
#pragma once

// ------------------------------------------------------------ Grenzen
constexpr float SETPOINT_MIN = 15.0f;
constexpr float SETPOINT_MAX = 55.0f;   // RA-4
constexpr float OVERTEMP_MIN = 30.0f;
constexpr float OVERTEMP_MAX = 65.0f;   // Thermoschalter in der Platte: 70 °C
constexpr float OVERTEMP_GAP = 2.0f;    // Sollwert mind. so weit unter der Übertemperatur
