// Heizbox – Regler für 4 Schalen-Heizplatten in der Dunkelkammer
// Arduino Nano ESP32, ADS1115 (4 × NTC 10k B3950), 4 × 24 V / 70 W, rundes GC9A01-Display, 3 Taster.
//
// Aufbau:
//   control_core  Regelung (PID), Leistungsplanung, Fühler-/Übertemperaturüberwachung (ohne Hardware)
//   control       Mess- und Heizungs-Tasks, Einstellungen, Sperren
//   controller    ein Regelzyklus für alle Kanäle (ohne Hardware)
//   frontend/ui/gfx  Taster, Menü und Zeichnen (ohne Hardware, läuft auch im Simulator)
//   display       GC9A01-Treiber mit abschaltbarer Versorgung
//   dieses File   Verbindung der Teile mit der Hardware

#include "config.h"
#include "control.h"
#include "display.h"
#include "frontend.h"

// ------------------------------------------------------------ Aktionen aus dem Menü
class Actions : public UiActions {
 public:
  void setSetpoint(int ch, float sp) override { control::setSetpoint(ch, sp); }
  void setEnabled(int ch, bool en) override { control::setEnabled(ch, en); }
  void setMaxPower(int ch, float f) override { control::setMaxPower(ch, f); }
  bool acknowledge(int ch) override { return control::acknowledge(ch); }
  void setOverTemp(float t) override {
    control::lock();
    control::settings().guard.overTemp = t;
    control::settings().sanitize();  // Sollwerte ggf. unter die neue Grenze ziehen
    control::unlock();
    control::markDirty();
  }
  void setBrightness(int b) override {
    control::lock();
    control::settings().brightness = b;
    control::unlock();
    control::markDirty();
  }
  void setDisplayTimeout(int s) override {
    control::lock();
    control::settings().displayTimeout = s;
    control::unlock();
    control::markDirty();
  }
};

static Actions g_actions;

static UiSnapshot snapshot() {
  UiSnapshot u = {};
  control::lock();
  const Settings& s = control::settings();
  const SystemStatus& st = control::status();
  for (int i = 0; i < NCH; i++) {
    u.ch[i].temp = st.ch[i].temp;
    u.ch[i].setpoint = s.setpoint[i];
    u.ch[i].duty = st.ch[i].duty;
    u.ch[i].maxPower = s.maxPower[i];
    u.ch[i].enabled = s.enabled[i];
    u.ch[i].fault = st.ch[i].fault;
  }
  u.totalWatt = st.totalWatt;
  u.powerLimited = st.powerLimited;
  u.overTemp = s.guard.overTemp;
  u.brightness = s.brightness;
  u.displayTimeout = s.displayTimeout;
  u.budgetWatt = s.psuWatt * s.budgetPct / 100.0f;
  u.maxConcurrent = s.maxConcurrent();
  u.uptime = st.uptime;
  control::unlock();
  u.version = FW_VERSION;
  return u;
}

// ------------------------------------------------------------ Hardware für die Bedienung
class Hw : public FrontendHw {
 public:
  void displayPower(bool on) override {
    if (on) {
      Settings s = control::settingsCopy();
      display::powerOn(s.rotation, s.bgr);
    } else {
      display::powerOff();
    }
  }
  void displayShow(const Canvas& c, int brightness) override { display::show(c, brightness); }
  UiSnapshot snapshot() override { return ::snapshot(); }
};

static Hw g_hw;
static Frontend g_front(g_actions, g_hw);

// ------------------------------------------------------------ Start
void setup() {
  control::begin();  // schaltet zuerst die Heizungen sicher aus
  Serial.begin(115200);

  pinMode(PIN_BTN_UP, INPUT_PULLUP);
  pinMode(PIN_BTN_DOWN, INPUT_PULLUP);
  pinMode(PIN_BTN_OK, INPUT_PULLUP);

  // Die RGB-LED des Nano bleibt aus (aktiv LOW) – Dunkelkammer
  pinMode(LED_RED, OUTPUT);   digitalWrite(LED_RED, HIGH);
  pinMode(LED_GREEN, OUTPUT); digitalWrite(LED_GREEN, HIGH);
  pinMode(LED_BLUE, OUTPUT);  digitalWrite(LED_BLUE, HIGH);

  display::powerOff();
  g_front.begin(millis());  // nach dem Einschalten kurz anzeigen
  Serial.printf("Heizbox %s gestartet\n", FW_VERSION);
}

static uint32_t g_lastLog = 0;

void loop() {
  bool pressed[3] = {digitalRead(PIN_BTN_UP) == LOW, digitalRead(PIN_BTN_DOWN) == LOW,
                     digitalRead(PIN_BTN_OK) == LOW};
  g_front.tick(millis(), pressed);
  control::saveIfDue();

  // Messwerte alle 5 s auf die serielle Schnittstelle (USB), hilfreich bei der Inbetriebnahme
  if (millis() - g_lastLog > 5000) {
    g_lastLog = millis();
    SystemStatus st = control::statusCopy();
    Serial.printf("ADC %s |", st.adcOk ? "ok" : "FEHLER");
    for (int i = 0; i < NCH; i++)
      Serial.printf(" K%d %.3f V %.2f °C %3.0f%% %s |", i + 1, st.ch[i].volts, st.ch[i].temp,
                    st.ch[i].duty * 100, faultShort(st.ch[i].fault));
    Serial.printf(" %.0f W\n", st.totalWatt);
  }
  delay(5);
}
