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
    ChannelStatus& c = st.ch[i];
    c.volts = ok[i] ? volts[i] : NAN;
    c.temp = guard_[i].temperature();
    c.plugged = guard_[i].plugged();
    c.runSeconds = guard_[i].runSeconds();
    c.fault = guard_[i].fault();
  }
  st.adcOk = adcOk;
}

void Controller::regulate(const Settings& s, float dt, Schedule& out) {
  float want[NCH];
  for (int i = 0; i < NCH; i++) {
    ChannelStatus& c = st.ch[i];
    if (!c.plugged || c.fault != Fault::None || isnan(c.temp)) {
      pid_[i].reset();
      guard_[i].resetNoRise();
      want[i] = 0;
    } else {
      want[i] = pid_[i].update(s.setpoint, c.temp, dt, s.pid, 1.0f);
      guard_[i].onOutput(want[i], c.temp, s.setpoint, dt, s.guard);
      c.runSeconds = guard_[i].runSeconds();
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
    bool ok = guard_[i].acknowledge(s.guard);
    if (ok) {
      pid_[i].reset();
      st.ch[i].fault = Fault::None;
      st.ch[i].runSeconds = 0;
    }
    all = all && ok;
  }
  return all;
}
