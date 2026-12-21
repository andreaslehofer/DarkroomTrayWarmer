#include "control_core.h"

// ---------------------------------------------------------------- NTC
float ntcTemperature(float v, const NtcParams& p) {
  // Teiler: 3,3 V -- Rref -- (Messpunkt) -- NTC -- GND
  if (v <= 0.02f * p.vcc || v >= 0.98f * p.vcc) return NAN;
  float r = p.rRef * v / (p.vcc - v);
  float invT = 1.0f / 298.15f + logf(r / p.r25) / p.beta;
  float t = 1.0f / invT - 273.15f;
  if (t < -30.0f || t > 150.0f) return NAN;
  return t;
}

// ---------------------------------------------------------------- PID
static inline float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }

float Pid::update(float sp, float meas, float dt, const PidParams& p, float outMax) {
  if (isnan(meas) || dt <= 0) return 0;
  float e = sp - meas;

  // D-Anteil auf den Messwert (kein Sprung bei Sollwertänderung), gefiltert
  float d = 0;
  if (p.td > 0 && !isnan(lastMeas_)) {
    float slope = (meas - lastMeas_) / dt;
    dFilt_ += (slope - dFilt_) * clampf(dt / 20.0f, 0, 1);
    d = -p.kp * p.td * dFilt_;
  }
  lastMeas_ = meas;

  float pTerm = p.kp * e;

  // I-Anteil mit Anti-Windup: nicht weiter in die Sättigung hinein integrieren
  if (p.ti > 0) {
    float newI = integ_ + p.kp / p.ti * e * dt;
    float trial = pTerm + newI + d;
    bool pushesSat = (trial > outMax && e > 0) || (trial < 0 && e < 0);
    if (!pushesSat) integ_ = newI;
  }
  integ_ = clampf(integ_, 0, outMax);

  return clampf(pTerm + integ_ + d, 0, outMax);
}

// ---------------------------------------------------------------- Leistungsplanung
void planSchedule(const float duty[NCH], int maxConcurrent, Schedule& s, float out[NCH]) {
  float sum = 0;
  for (int i = 0; i < NCH; i++) {
    out[i] = clampf(isnan(duty[i]) ? 0 : duty[i], 0, 1);
    sum += out[i];
  }
  if (maxConcurrent < 0) maxConcurrent = 0;
  if (sum > maxConcurrent) {
    float k = sum > 0 ? maxConcurrent / sum * 0.999f : 0;  // kleine Reserve gegen Rundung
    for (int i = 0; i < NCH; i++) out[i] *= k;
  }
  float pos = 0;
  for (int i = 0; i < NCH; i++) {
    s.start[i] = pos;
    s.len[i] = out[i];
    pos += out[i];
    while (pos >= 1.0f) pos -= 1.0f;
  }
}

bool scheduleIsOn(const Schedule& s, int ch, float phase) {
  float len = s.len[ch];
  if (len <= 0.0005f) return false;
  if (len >= 0.9995f) return true;
  float rel = phase - s.start[ch];
  if (rel < 0) rel += 1.0f;
  return rel < len - 1e-5f;  // winziger Abstand, damit sich Nachbarn nie berühren
}

// ---------------------------------------------------------------- Überwachung
const char* faultShort(Fault f) {
  switch (f) {
    case Fault::None: return "";
    case Fault::SensorOpen: return "NTC offen";
    case Fault::SensorShort: return "NTC kurz";
    case Fault::SensorJump: return "NTC ?";
    case Fault::OverTemp: return "Übertemp.";
    case Fault::NoRise: return "heizt nicht";
    case Fault::AdcFail: return "ADC";
  }
  return "?";
}

const char* faultText(Fault f) {
  switch (f) {
    case Fault::None: return "";
    case Fault::SensorOpen: return "Fühler offen – Platte nicht gesteckt oder Kabel unterbrochen";
    case Fault::SensorShort: return "Fühler kurzgeschlossen";
    case Fault::SensorJump: return "Fühler liefert sprunghafte Werte – Wackelkontakt?";
    case Fault::OverTemp: return "Übertemperatur – Kanal abgeschaltet";
    case Fault::NoRise: return "Volle Leistung, aber keine Erwärmung – Fühler lose oder Heizung defekt?";
    case Fault::AdcFail: return "Messwandler (ADS1115) antwortet nicht";
  }
  return "?";
}

float ChannelGuard::onMeasurement(float raw, bool sensorOk, bool shortCircuit, bool adcOk, float dt,
                                  const GuardParams& p) {
  (void)dt;
  if (!adcOk) {
    badSensor_ = badSensor_ + 3 > 12 ? 12 : badSensor_ + 3;
    if (badSensor_ >= 9) { trip(Fault::AdcFail); valid_ = false; }
    return valid_ ? filt_ : NAN;
  }
  if (!sensorOk || isnan(raw)) {
    // Undichte Zählung: 3 Fehlmessungen in Folge, oder häufige einzelne, lösen aus
    badSensor_ = badSensor_ + 3 > 12 ? 12 : badSensor_ + 3;  // begrenzt: nach Reparatur schnell wieder gut
    if (badSensor_ >= 9) {
      trip(shortCircuit ? Fault::SensorShort : Fault::SensorOpen);
      valid_ = false;
      filt_ = NAN;
    }
    return valid_ ? filt_ : NAN;
  }
  if (badSensor_ > 0) badSensor_--;

  if (!valid_ || isnan(filt_)) {
    filt_ = raw;
    valid_ = true;
    jumps_ = 0;
  } else if (fabsf(raw - filt_) > p.jumpK) {
    if (++jumps_ >= p.jumpCount) {
      trip(Fault::SensorJump);
      filt_ = raw;  // Anzeige folgt trotzdem dem Messwert
      jumps_ = 0;
    }
    // Ausreißer nicht in den Filter übernehmen
  } else {
    jumps_ = 0;
    filt_ += (raw - filt_) * 0.3f;  // ca. 1 s Zeitkonstante bei 4 Messungen/s
  }

  if (filt_ >= p.overTemp) trip(Fault::OverTemp);
  return filt_;
}

void ChannelGuard::onOutput(float output, float temp, float sp, float dt, const GuardParams& p) {
  if (p.noRiseSeconds <= 0 || isnan(temp) || output < 0.8f || temp > sp - 3.0f) {
    resetNoRise();
    return;
  }
  if (isnan(nrStartT_)) nrStartT_ = temp;
  nrTime_ += dt;
  if (nrTime_ >= p.noRiseSeconds) {
    if (temp - nrStartT_ < p.noRiseMinK) trip(Fault::NoRise);
    nrTime_ = 0;
    nrStartT_ = temp;
  }
}

bool ChannelGuard::acknowledge(float temp, const GuardParams& p) {
  switch (fault_) {
    case Fault::None: return true;
    case Fault::OverTemp:
      if (isnan(temp) || temp > p.overTemp - 3.0f) return false;
      break;
    case Fault::SensorOpen:
    case Fault::SensorShort:
    case Fault::AdcFail:
      if (!valid_ || badSensor_ > 0) return false;
      break;
    default: break;
  }
  fault_ = Fault::None;
  jumps_ = 0;
  resetNoRise();
  return true;
}
