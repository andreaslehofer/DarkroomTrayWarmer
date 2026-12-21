// Regel- und Sicherheitslogik ohne Hardwarezugriff.
// Wird auf dem ESP32 und im PC-Test (firmware/test) gleich verwendet.
#pragma once
#include <stdint.h>
#include <math.h>

constexpr int NCH = 4;

// ---------------------------------------------------------------- NTC
struct NtcParams {
  float beta = 3950.0f;   // B-Wert
  float r25 = 10000.0f;   // Nennwiderstand bei 25 °C
  float rRef = 10000.0f;  // Vorwiderstand nach 3,3 V (R19..R22)
  float vcc = 3.30f;      // Versorgung des Teilers
};

// Spannung am NTC (V) -> Temperatur (°C). NAN bei offen/kurz.
float ntcTemperature(float volts, const NtcParams& p);

// ---------------------------------------------------------------- PID
struct PidParams {
  float kp = 0.15f;   // Ausgang (0..1) pro Kelvin, 0,15 = 15 % Leistung je K Abweichung
  float ti = 600.0f;  // Nachstellzeit in s (0 = kein I-Anteil)
  float td = 0.0f;    // Vorhaltzeit in s (0 = kein D-Anteil)
};

class Pid {
 public:
  // Liefert die Stellgröße 0..outMax.
  float update(float setpoint, float measured, float dt, const PidParams& p, float outMax);
  void reset() { integ_ = 0; lastMeas_ = NAN; dFilt_ = 0; }
  float integral() const { return integ_; }

 private:
  float integ_ = 0;
  float lastMeas_ = NAN;
  float dFilt_ = 0;
};

// ---------------------------------------------------------------- Leistungsplanung
// Zeitproportionale Ansteuerung: Fensterlänge T, jeder Kanal ist einen Teil davon an.
// Die Einschaltzeiten werden reihum hintereinander gelegt, dadurch sind nie mehr als
// ceil(Summe der Tastgrade) Kanäle gleichzeitig an. Die Summe wird auf maxConcurrent
// begrenzt, also gilt auch für den Spitzenstrom: Kanäle gleichzeitig <= maxConcurrent.
struct Schedule {
  float start[NCH];  // Phase 0..1
  float len[NCH];    // Anteil 0..1
};

// duty: gewünschte Tastgrade 0..1. maxConcurrent: wie viele Platten das Netzteil
// gleichzeitig tragen darf. Gibt die tatsächlich verwendeten Tastgrade in dutyOut zurück.
void planSchedule(const float duty[NCH], int maxConcurrent, Schedule& s, float dutyOut[NCH]);

// Ist Kanal ch bei Phase (0..1) an?
bool scheduleIsOn(const Schedule& s, int ch, float phase);

// ---------------------------------------------------------------- Kanalüberwachung
enum class Fault : uint8_t {
  None = 0,
  SensorShort,   // NTC kurzgeschlossen
  SensorJump,    // unplausible Sprünge oder ständiges Ab-/Anstecken (Wackelkontakt)
  OverTemp,      // Übertemperatur
  NoRise,        // volle Leistung, aber keine Erwärmung (Fühler lose? Heizung defekt?)
  AdcFail,       // ADS1115 antwortet nicht
  Timeout,       // 12 h Dauerbetrieb erreicht
};

const char* faultShort(Fault f);  // kurz, fürs Display
const char* faultText(Fault f);   // Klartext (seriell, Simulator)

struct GuardParams {
  float overTemp = 58.0f;       // Abschaltgrenze °C
  float noRiseSeconds = 600.0f; // so lange >= 80 % Leistung ...
  float noRiseMinK = 1.5f;      // ... muss die Temperatur mindestens so viel steigen
  float jumpK = 5.0f;           // größerer Sprung zwischen zwei Messungen = Ausreißer
  int jumpCount = 3;            // so viele Ausreißer in Folge = Fehler
  float plugSeconds = 5.0f;     // so lange muss der Fühler stabil messen, bis geheizt wird
  float maxRunSeconds = 12 * 3600.0f;  // Dauerbetrieb, danach Abschaltung
};

// Überwacht einen Kanal. Ein offener Fühler bedeutet "Platte nicht gesteckt" (kein Fehler).
class ChannelGuard {
 public:
  // Neue Messung. raw = Temperatur aus ntcTemperature (NAN = offen/kurz),
  // shortCircuit = NAN kam von einem Kurzschluss (sonst offen).
  void onMeasurement(float raw, bool sensorOk, bool shortCircuit, bool adcOk, float dt,
                     const GuardParams& p);
  // Nach der Regelung: prüft "keine Erwärmung" und die Laufzeit. output = Stellgröße 0..1
  void onOutput(float output, float temp, float setpoint, float dt, const GuardParams& p);
  // Ein Fehler wird nur gesetzt, nie von selbst gelöscht.
  void trip(Fault f) { if (fault_ == Fault::None) fault_ = f; }
  // Quittieren: klappt nur, wenn die Ursache weg ist. true = gelöscht. Startet die Laufzeit neu.
  bool acknowledge(const GuardParams& p);
  Fault fault() const { return fault_; }
  bool sensorValid() const { return valid_; }
  bool plugged() const { return valid_ && validTime_ >= plugNeeded_; }
  float temperature() const { return valid_ ? filt_ : NAN; }
  float runSeconds() const { return runTime_; }
  void resetNoRise() { nrTime_ = 0; nrStartT_ = NAN; }

 private:
  Fault fault_ = Fault::None;
  bool valid_ = false;
  float filt_ = NAN;
  float validTime_ = 0, plugNeeded_ = 5;
  int jumps_ = 0;
  int openCount_ = 0;
  int shortCount_ = 0;
  int adcCount_ = 0;
  float wobble_ = 0;   // Zähler für Ab-/Anstecken, klingt mit 1 pro Minute ab
  float nrTime_ = 0;
  float nrStartT_ = NAN;
  float runTime_ = 0;
};
