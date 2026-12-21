#include "settings.h"
#include "grenzen.h"
#include <math.h>

static float clampf(float x, float lo, float hi) {
  if (isnan(x)) return lo;
  return x < lo ? lo : (x > hi ? hi : x);
}

int Settings::maxConcurrent() const {
  float budget = psuWatt * budgetPct / 100.0f;
  int n = (int)floorf(budget / heaterWatt + 1e-3f);
  return n < 0 ? 0 : (n > NCH ? NCH : n);
}

void Settings::sanitize() {
  guard.overTemp = clampf(guard.overTemp, OVERTEMP_MIN, OVERTEMP_MAX);
  for (int i = 0; i < NCH; i++) {
    setpoint[i] = clampf(setpoint[i], SETPOINT_MIN, fminf(SETPOINT_MAX, guard.overTemp - OVERTEMP_GAP));
    maxPower[i] = clampf(maxPower[i], 0.1f, 1.0f);
    offset[i] = clampf(offset[i], -5, 5);
  }
  pid.kp = clampf(pid.kp, 0.001f, 5);
  pid.ti = clampf(pid.ti, 0, 10000);
  pid.td = clampf(pid.td, 0, 1000);
  guard.noRiseSeconds = clampf(guard.noRiseSeconds, 0, 3600);
  ntc.beta = clampf(ntc.beta, 2000, 6000);
  ntc.r25 = clampf(ntc.r25, 1000, 200000);
  ntc.rRef = clampf(ntc.rRef, 1000, 200000);
  ntc.vcc = clampf(ntc.vcc, 3.0f, 3.6f);
  psuWatt = clampf(psuWatt, 10, 2000);
  budgetPct = clampf(budgetPct, 10, 100);
  heaterWatt = clampf(heaterWatt, 5, 200);
  brightness = (uint8_t)clampf(brightness, 1, 10);
  displayTimeout = (uint16_t)clampf(displayTimeout, 0, 3600);
  rotation &= 3;
}

