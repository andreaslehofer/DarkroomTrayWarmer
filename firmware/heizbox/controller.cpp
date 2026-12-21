#include "controller.h"

void Controller::measure(const float volts[NCH], const bool ok[NCH], const Settings& s, float dt) {
  bool adcOk = true;
  for (int i = 0; i < NCH; i++) {
    if (!ok[i]) adcOk = false;
    float raw = NAN;
    bool sensorOk = false, shortC = false;
    if (ok[i]) {
      raw = ntcTemperature(volts[i], s.ntc);
      sensorOk = !isnan(raw);
      shortC = volts[i] < s.ntc.vcc * 0.5f;  // ungültig in der unteren Hälfte = Kurzschluss
      if (sensorOk) raw += s.offset[i];
    }
    guard_[i].onMeasurement(raw, sensorOk, shortC, ok[i], dt, s.guard);
    if (!s.enabled[i]) {
      // Abgeschaltete Kanäle merken sich keine Fehler: angezeigt wird der Ist-Zustand
      guard_[i].acknowledge(guard_[i].temperature(), s.guard);
    }
    ChannelStatus& c = st.ch[i];
    c.volts = ok[i] ? volts[i] : NAN;
    c.temp = guard_[i].sensorValid() ? guard_[i].temperature() : NAN;
    c.fault = guard_[i].fault();
  }
  st.adcOk = adcOk;
}

void Controller::regulate(const Settings& s, float dt, Schedule& out) {
  float want[NCH];
  for (int i = 0; i < NCH; i++) {
    ChannelStatus& c = st.ch[i];
    if (!s.enabled[i] || c.fault != Fault::None || isnan(c.temp)) {
      pid_[i].reset();
      guard_[i].resetNoRise();
      want[i] = 0;
    } else {
      want[i] = pid_[i].update(s.setpoint[i], c.temp, dt, s.pid, s.maxPower[i]);
      guard_[i].onOutput(want[i], c.temp, s.setpoint[i], dt, s.guard);
      if (guard_[i].fault() != Fault::None) {  // gerade ausgelöst
        want[i] = 0;
        c.fault = guard_[i].fault();
      }
    }
    c.output = want[i];
  }
  float duty[NCH];
  int maxC = s.maxConcurrent();
  planSchedule(want, maxC, out, duty);
  float sumWant = 0, total = 0;
  for (int i = 0; i < NCH; i++) {
    sumWant += want[i];
    st.ch[i].duty = duty[i];
    total += duty[i] * s.heaterWatt;
  }
  st.totalWatt = total;
  st.powerLimited = sumWant > maxC;
}

bool Controller::acknowledge(int ch, const Settings& s) {
  bool all = true;
  for (int i = 0; i < NCH; i++) {
    if (ch >= 0 && i != ch) continue;
    bool ok = guard_[i].acknowledge(guard_[i].temperature(), s.guard);
    if (ok) {
      pid_[i].reset();
      st.ch[i].fault = Fault::None;
    }
    all = all && ok;
  }
  return all;
}

void Controller::onEnable(int ch) {
  pid_[ch].reset();
  guard_[ch].resetNoRise();
}
