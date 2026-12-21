// Feste Einstellungen der Reglerbox: Pins, Grenzen, Zeiten.
// Pins laut Platine heizbox.kicad_pcb (Rev 1). Die Namen D2, A1 … gelten in beiden
// Pin-Nummerierungs-Modi des Boards "Arduino Nano ESP32".
#pragma once
#include <Arduino.h>

#define FW_VERSION "1.0.0"

// ------------------------------------------------------------ Pins
// Heizkanäle 1–4: HIGH = MOSFET an (TC4427 nichtinvertierend, 100k Pulldown auf der Platine)
static const uint8_t PIN_HEAT[4] = {D2, D3, D4, D5};

// Taster gegen GND (J6 Pin 8–10), interne Pullups.
// Im Deckel von links nach rechts: AB, OK, AUF – verdrahtet als Taster 1, 2, 3.
static const uint8_t PIN_BTN_DOWN = D6;  // Taster 1 = links  = ab
static const uint8_t PIN_BTN_OK = D7;    // Taster 2 = Mitte  = OK
static const uint8_t PIN_BTN_UP = D12;   // Taster 3 = rechts = auf

// Display GC9A01 über J6
static const uint8_t PIN_DISP_RST = D8;
static const uint8_t PIN_DISP_DC = D9;
static const uint8_t PIN_DISP_CS = D10;
static const uint8_t PIN_DISP_MOSI = D11;
static const uint8_t PIN_DISP_SCK = D13;
static const uint8_t PIN_DISP_EN = A1;  // LOW = Display-Versorgung an (P-MOSFET Q5, 10k Pullup)

// ADS1115 (Adresse 0x48, ADDR an GND)
static const uint8_t PIN_SDA = A4;
static const uint8_t PIN_SCL = A5;
static const uint8_t ADS_ADDR = 0x48;

// ------------------------------------------------------------ Zeiten
static const uint32_t MEASURE_PERIOD_MS = 250;   // alle 4 Kanäle messen
static const uint32_t CONTROL_PERIOD_MS = 1000;  // PID-Rechnung
static const uint32_t PWM_WINDOW_MS = 2000;      // Fenster der zeitproportionalen Ansteuerung
static const uint32_t PWM_TICK_MS = 10;          // Auflösung 0,5 %
static const uint32_t SCHEDULE_STALE_MS = 5000;  // Regelung hängt -> alles aus
static const uint32_t WATCHDOG_S = 8;

#include "grenzen.h"
