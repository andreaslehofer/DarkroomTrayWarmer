// Simulator der Reglerbox für den Browser (WebAssembly).
// Verwendet unverändert den Firmware-Code für Menü, Taster, Zeichnen, Regelung und
// Überwachung (firmware/heizbox/*.cpp). Simuliert werden nur die Hardware:
// Platten mit Schale, NTC-Spannungen am ADS1115, Heizungsausgänge, Display.
#include <emscripten/emscripten.h>
#include <math.h>
#include <stdlib.h>
#include "controller.h"
#include "frontend.h"
#include "grenzen.h"

static Settings g_set;
static Controller g_ctl;
static Schedule g_sched = {};
static double g_simTime = 0;     // s
static double g_nextMeasure = 0, g_nextControl = 0;
static int g_saves = 0;

// ------------------------------------------------------------ Platten-Modell
enum FaultSim { F_NONE = 0, F_NTC_OPEN, F_NTC_SHORT, F_HEATER_DEAD, F_SENSOR_LOOSE };
struct Plate {
  double Tp = 18, Tl = 18, Ts = 18;  // Platte, Schale, Fühler
  double Cp = 700, Cl = 4500, G12 = 3.5, Gpa = 0.8, Gla = 1.5;
  double onTime = 0, total = 0;      // für die Anzeige der mittleren Leistung
  int fault = F_NONE;
  bool plugged = true;
};
static Plate g_pl[NCH];
static double g_ambient = 18;
static bool g_adcFail = false;

static float ntcVolts(double t) {
  const NtcParams& p = g_set.ntc;
  double r = p.r25 * exp(p.beta * (1.0 / (t + 273.15) - 1.0 / 298.15));
  double v = p.vcc * r / (r + p.rRef);
  v += ((rand() % 2001) - 1000) * 1e-7 * 4.096;  // ±0,4 mV Rauschen
  return (float)v;
}

static void plantStep(double dt) {
  double phase = fmod(g_simTime, 2.0) / 2.0;
  for (int i = 0; i < NCH; i++) {
    Plate& p = g_pl[i];
    bool on = scheduleIsOn(g_sched, i, (float)phase);
    double P = (on && p.fault != F_HEATER_DEAD && p.plugged) ? g_set.heaterWatt : 0;
    double q12 = p.G12 * (p.Tp - p.Tl);
    p.Tp += (P - q12 - p.Gpa * (p.Tp - g_ambient)) / p.Cp * dt;
    p.Tl += (q12 - p.Gla * (p.Tl - g_ambient)) / p.Cl * dt;
    double target = p.fault == F_SENSOR_LOOSE ? g_ambient : p.Tp;
    p.Ts += (target - p.Ts) * dt / 5.0;
    p.onTime = p.onTime * (1 - dt / 20) + (on ? dt / 20 : 0);
  }
}

static void advance(double seconds) {
  const double dt = 0.01;
  double end = g_simTime + seconds;
  while (g_simTime < end) {
    if (g_simTime >= g_nextMeasure) {
      g_nextMeasure += 0.25;
      float v[NCH];
      bool ok[NCH];
      for (int i = 0; i < NCH; i++) {
        ok[i] = !g_adcFail;
        if (!g_pl[i].plugged) { v[i] = g_set.ntc.vcc * 0.9995f; continue; }
        switch (g_pl[i].fault) {
          case F_NTC_OPEN: v[i] = g_set.ntc.vcc * 0.9995f; break;
          case F_NTC_SHORT: v[i] = 0.0005f; break;
          default: v[i] = ntcVolts(g_pl[i].Ts);
        }
      }
      g_ctl.measure(v, ok, g_set, 0.25f);
    }
    if (g_simTime >= g_nextControl) {
      g_nextControl += 1.0;
      g_ctl.regulate(g_set, 1.0f, g_sched);
      g_ctl.st.uptime = (uint32_t)g_simTime;
    }
    plantStep(dt);
    g_simTime += dt;
  }
}

// ------------------------------------------------------------ Verbindung zum Frontend
class SimActions : public UiActions {
 public:
  void setSetpoint(float sp) override { g_set.setpoint = sp; g_set.sanitize(); g_saves++; }
  bool acknowledge() override { return g_ctl.acknowledge(-1, g_set); }
};

static uint8_t g_screen[Canvas::W * Canvas::H];
static int g_shownBrightness = 4;
static bool g_displayOn = false;
static int g_frames = 0;

class SimHw : public FrontendHw {
 public:
  void displayPower(bool on) override {
    g_displayOn = on;
    for (auto& b : g_screen) b = 0;
  }
  void displayShow(const Canvas& c, int brightness) override {
    for (int i = 0; i < Canvas::W * Canvas::H; i++) g_screen[i] = c.buf[i];
    g_shownBrightness = brightness;
    g_frames++;
  }
  UiSnapshot snapshot() override {
    UiSnapshot u = {};
    for (int i = 0; i < NCH; i++) {
      u.ch[i].temp = g_ctl.st.ch[i].temp;
      u.ch[i].plugged = g_ctl.st.ch[i].plugged;
      u.ch[i].fault = g_ctl.st.ch[i].fault;
    }
    u.setpoint = g_set.setpoint;
    u.setpointMax = fminf(SETPOINT_MAX, g_set.guard.overTemp - OVERTEMP_GAP);
    u.brightness = g_set.brightness;
    u.displayTimeout = g_set.displayTimeout;
    return u;
  }
};

static SimActions g_actions;
static SimHw g_hw;
static Frontend* g_front = nullptr;

// ------------------------------------------------------------ Schnittstelle für JavaScript
extern "C" {

EMSCRIPTEN_KEEPALIVE void sim_init(double nowMs) {
  g_set = Settings();
  g_set.sanitize();
  g_ctl = Controller();
  for (auto& p : g_pl) p = Plate();
  g_pl[2].plugged = g_pl[3].plugged = false;  // Start: Platten 1 und 2 gesteckt
  g_simTime = g_nextMeasure = g_nextControl = 0;
  advance(1.0);  // erste Messwerte
  delete g_front;
  g_front = new Frontend(g_actions, g_hw);
  g_front->begin((uint32_t)nowMs);
}

// Echtzeit für Taster und Display, beschleunigte Zeit für die Platten
EMSCRIPTEN_KEEPALIVE void sim_tick(double nowMs, int buttons, double simSeconds) {
  if (simSeconds > 0) advance(simSeconds > 3600 ? 3600 : simSeconds);
  bool pressed[3] = {(buttons & 1) != 0, (buttons & 2) != 0, (buttons & 4) != 0};
  g_front->tick((uint32_t)nowMs, pressed);
}

EMSCRIPTEN_KEEPALIVE uint8_t* sim_screen() { return g_screen; }
EMSCRIPTEN_KEEPALIVE int sim_display_on() { return g_displayOn; }
EMSCRIPTEN_KEEPALIVE int sim_brightness() { return g_shownBrightness; }
EMSCRIPTEN_KEEPALIVE int sim_frames() { return g_frames; }
EMSCRIPTEN_KEEPALIVE double sim_time() { return g_simTime; }
EMSCRIPTEN_KEEPALIVE int sim_saves() { return g_saves; }
EMSCRIPTEN_KEEPALIVE double sim_total_watt() { return g_ctl.st.totalWatt; }

// what: 0 Platte, 1 Schale, 2 Fühler (Regler), 3 Heizleistung 0..1, 4 Sollwert,
//       5 als gesteckt erkannt, 6 Fehlercode, 7 simulierte Störung, 8 simuliert gesteckt, 9 Restzeit s
EMSCRIPTEN_KEEPALIVE double sim_channel(int ch, int what) {
  const Plate& p = g_pl[ch];
  switch (what) {
    case 0: return p.Tp;
    case 1: return p.Tl;
    case 2: return g_ctl.st.ch[ch].temp;
    case 3: return g_ctl.st.ch[ch].duty;
    case 4: return g_set.setpoint;
    case 5: return g_ctl.st.ch[ch].plugged;
    case 6: return (int)g_ctl.st.ch[ch].fault;
    case 7: return p.fault;
    case 8: return p.plugged;
    case 9: return g_set.guard.maxRunSeconds - g_ctl.st.ch[ch].runSeconds;
  }
  return 0;
}

EMSCRIPTEN_KEEPALIVE const char* sim_fault_text(int ch) { return faultText(g_ctl.st.ch[ch].fault); }
EMSCRIPTEN_KEEPALIVE void sim_set_fault(int ch, int f) { g_pl[ch].fault = f; }
EMSCRIPTEN_KEEPALIVE void sim_set_plugged(int ch, int on) {
  if (on && !g_pl[ch].plugged) g_pl[ch].Tp = g_pl[ch].Ts = g_ambient;  // kalte Platte
  g_pl[ch].plugged = on != 0;
}
EMSCRIPTEN_KEEPALIVE void sim_set_adc_fail(int f) { g_adcFail = f != 0; }
EMSCRIPTEN_KEEPALIVE void sim_set_ambient(double t) { g_ambient = t; }
EMSCRIPTEN_KEEPALIVE void sim_set_liquid(int ch, double litres) {
  g_pl[ch].Cl = 300 + litres * 4180;
}
EMSCRIPTEN_KEEPALIVE void sim_set_psu(double watt) { g_set.psuWatt = watt; g_set.sanitize(); }
}
