// Einstellungen im Flash (Preferences / NVS)
#include "settings.h"
#include <Preferences.h>

static const char* NS = "heizbox";

void settingsLoad(Settings& s) {
  Preferences p;
  if (!p.begin(NS, true)) { s.sanitize(); return; }  // noch nichts gespeichert
  char k[8];
  for (int i = 0; i < NCH; i++) {
    snprintf(k, sizeof k, "sp%d", i);  s.setpoint[i] = p.getFloat(k, s.setpoint[i]);
    snprintf(k, sizeof k, "en%d", i);  s.enabled[i] = p.getBool(k, s.enabled[i]);
    snprintf(k, sizeof k, "mp%d", i);  s.maxPower[i] = p.getFloat(k, s.maxPower[i]);
    snprintf(k, sizeof k, "of%d", i);  s.offset[i] = p.getFloat(k, s.offset[i]);
  }
  s.pid.kp = p.getFloat("kp", s.pid.kp);
  s.pid.ti = p.getFloat("ti", s.pid.ti);
  s.pid.td = p.getFloat("td", s.pid.td);
  s.guard.overTemp = p.getFloat("ot", s.guard.overTemp);
  s.guard.noRiseSeconds = p.getFloat("nr", s.guard.noRiseSeconds);
  s.ntc.beta = p.getFloat("beta", s.ntc.beta);
  s.ntc.r25 = p.getFloat("r25", s.ntc.r25);
  s.ntc.rRef = p.getFloat("rref", s.ntc.rRef);
  s.ntc.vcc = p.getFloat("vcc", s.ntc.vcc);
  s.psuWatt = p.getFloat("psu", s.psuWatt);
  s.budgetPct = p.getFloat("bud", s.budgetPct);
  s.heaterWatt = p.getFloat("hw", s.heaterWatt);
  s.brightness = p.getUChar("bri", s.brightness);
  s.displayTimeout = p.getUShort("dto", s.displayTimeout);
  s.rotation = p.getUChar("rot", s.rotation);
  s.bgr = p.getBool("bgr", s.bgr);
  p.end();
  s.sanitize();
}

void settingsSave(const Settings& s) {
  Preferences p;
  if (!p.begin(NS, false)) return;
  char k[8];
  for (int i = 0; i < NCH; i++) {
    snprintf(k, sizeof k, "sp%d", i);  p.putFloat(k, s.setpoint[i]);
    snprintf(k, sizeof k, "en%d", i);  p.putBool(k, s.enabled[i]);
    snprintf(k, sizeof k, "mp%d", i);  p.putFloat(k, s.maxPower[i]);
    snprintf(k, sizeof k, "of%d", i);  p.putFloat(k, s.offset[i]);
  }
  p.putFloat("kp", s.pid.kp);
  p.putFloat("ti", s.pid.ti);
  p.putFloat("td", s.pid.td);
  p.putFloat("ot", s.guard.overTemp);
  p.putFloat("nr", s.guard.noRiseSeconds);
  p.putFloat("beta", s.ntc.beta);
  p.putFloat("r25", s.ntc.r25);
  p.putFloat("rref", s.ntc.rRef);
  p.putFloat("vcc", s.ntc.vcc);
  p.putFloat("psu", s.psuWatt);
  p.putFloat("bud", s.budgetPct);
  p.putFloat("hw", s.heaterWatt);
  p.putUChar("bri", s.brightness);
  p.putUShort("dto", s.displayTimeout);
  p.putUChar("rot", s.rotation);
  p.putBool("bgr", s.bgr);
  p.end();
}

void settingsFactoryReset() {
  Preferences p;
  if (!p.begin(NS, false)) return;
  p.clear();
  p.end();
}
