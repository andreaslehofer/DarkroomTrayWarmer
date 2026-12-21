// PC-Test der Regel- und Sicherheitslogik (ohne Hardware).
// Bauen: g++ -O2 -I../heizbox sim_test.cpp ../heizbox/control_core.cpp -o sim_test && ./sim_test
#include "control_core.h"
#include <cstdio>
#include <cstdlib>
#include <cassert>

static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FEHLER: " __VA_ARGS__); printf("\n"); } } while (0)

// Platte (Alu + Folie) und Schale mit Flüssigkeit, beides gegen Raumluft
struct Plant {
  double Tp, Tl, Ts, Ta;
  double Cp = 700, Cl = 4500, G12 = 3.5, Gpa = 0.8, Gla = 1.5, P = 70;
  void step(double on, double dt) {
    double q12 = G12 * (Tp - Tl);
    Tp += (P * on - q12 - Gpa * (Tp - Ta)) / Cp * dt;
    Tl += (q12 - Gla * (Tl - Ta)) / Cl * dt;
    Ts += (Tp - Ts) * dt / 5.0;  // Fühlerverzögerung
  }
};

static void testNtc() {
  NtcParams p;
  // bei 25 °C liegt der Teiler genau in der Mitte
  float t = ntcTemperature(p.vcc / 2, p);
  CHECK(fabsf(t - 25.0f) < 0.01f, "NTC 25 °C: %.3f", t);
  // 50 °C: R = 10k*exp(3950*(1/323.15-1/298.15)) = 3588 Ohm
  float r = 3588.0f, v = p.vcc * r / (r + p.rRef);
  t = ntcTemperature(v, p);
  CHECK(fabsf(t - 50.0f) < 0.1f, "NTC 50 °C: %.3f", t);
  CHECK(isnan(ntcTemperature(p.vcc * 0.995f, p)), "NTC offen nicht erkannt");
  CHECK(isnan(ntcTemperature(0.01f, p)), "NTC kurz nicht erkannt");
}

static void testSchedule() {
  srand(1);
  for (int n = 0; n < 20000; n++) {
    float d[NCH];
    for (int i = 0; i < NCH; i++) d[i] = (rand() % 1001) / 1000.0f;
    int maxC = 1 + rand() % 4;
    Schedule s; float out[NCH];
    planSchedule(d, maxC, s, out);
    float sum = 0;
    for (int i = 0; i < NCH; i++) { sum += out[i]; CHECK(out[i] <= d[i] + 1e-6f, "Tastgrad erhöht"); }
    CHECK(sum <= maxC + 1e-4f, "Summe %.3f > %d", sum, maxC);
    // Abtasten: gleichzeitig eingeschaltete Kanäle und Ist-Tastgrad
    int on[NCH] = {0}, peak = 0;
    const int N = 2000;
    for (int k = 0; k < N; k++) {
      float ph = (k + 0.5f) / N; int c = 0;
      for (int i = 0; i < NCH; i++) if (scheduleIsOn(s, i, ph)) { c++; on[i]++; }
      if (c > peak) peak = c;
    }
    CHECK(peak <= maxC, "Spitze %d > %d", peak, maxC);
    for (int i = 0; i < NCH; i++) CHECK(fabsf(on[i] / (float)N - (out[i] > 0.9995f ? 1 : out[i] < 0.0005f ? 0 : out[i])) < 0.002f, "Tastgrad Kanal %d", i);
    if (fails > 5) return;
  }
}

static void simulate(const char* name, double sp, double ta, double liquidStart, PidParams pp, bool print, double maxOs = 1.0) {
  Plant pl{ta, liquidStart, ta, ta};
  Pid pid; ChannelGuard g; GuardParams gp;
  double maxT = 0, t = 0, out = 0, settle = -1; float lastErr = 0;
  const double period = 2.0;  // Fenster 2 s
  for (int step = 0; t < 4 * 3600; step++) {
    // Messung + Regelung jede Sekunde, Heizung im 10-ms-Raster
    float meas = (float)pl.Ts;
    g.onMeasurement(meas, true, false, true, 1.0f, gp);
    if (!g.plugged()) { for (int k = 0; k < 100; k++) { pl.step(0, 0.01); t += 0.01; } continue; }
    out = pid.update((float)sp, g.temperature(), 1.0f, pp, 1.0f);
    g.onOutput((float)out, g.temperature(), (float)sp, 1.0f, gp);
    for (int k = 0; k < 100; k++) {
      double ph = fmod(t, period) / period;
      pl.step(ph < out ? 1.0 : 0.0, 0.01);
      t += 0.01;
    }
    if (pl.Ts > maxT) maxT = pl.Ts;
    lastErr = (float)(sp - pl.Ts);
    if (settle < 0 && fabs(lastErr) < 0.3 && t > 60) settle = t;
    if (print && step % 600 == 0) printf("   t=%5.0f min  Platte %.2f  Schale %.2f  Ausgang %.2f\n", t / 60, pl.Ts, pl.Tl, out);
  }
  printf("%-34s Überschwingen %.2f K, Sollwert erreicht nach %.0f min, Restfehler %.2f K, Schale %.1f °C, Fehler: %s\n",
         name, maxT - sp, settle / 60, lastErr, pl.Tl, faultShort(g.fault()));
  CHECK(maxT - sp < maxOs, "%s: Überschwingen zu groß", name);
  CHECK(fabs(lastErr) < 0.2, "%s: Restfehler zu groß", name);
  CHECK(g.fault() == Fault::None, "%s: Fehler ausgelöst", name);
}

static void testGuard() {
  GuardParams gp; ChannelGuard g;
  for (int i = 0; i < 5; i++) g.onMeasurement(25, true, false, true, 0.25f, gp);
  CHECK(g.fault() == Fault::None, "Fehler ohne Grund");
  CHECK(!g.plugged(), "gilt nach 1,25 s schon als gesteckt");
  for (int i = 0; i < 20; i++) g.onMeasurement(25, true, false, true, 0.25f, gp);
  CHECK(g.plugged(), "Platte nach 6 s nicht erkannt");
  // eine einzelne Fehlmessung zieht die Platte nicht ab
  g.onMeasurement(NAN, false, false, true, 0.25f, gp);
  CHECK(g.plugged(), "einzelne Fehlmessung zieht ab");
  // zwei in Folge = abgesteckt, ohne Fehler
  g.onMeasurement(NAN, false, false, true, 0.25f, gp);
  CHECK(!g.plugged() && g.fault() == Fault::None, "Abstecken falsch behandelt");
  // Wackelkontakt: dreimal ab- und angesteckt in kurzer Zeit
  ChannelGuard w;
  for (int k = 0; k < 3; k++) {
    for (int i = 0; i < 24; i++) w.onMeasurement(25, true, false, true, 0.25f, gp);
    for (int i = 0; i < 2; i++) w.onMeasurement(NAN, false, false, true, 0.25f, gp);
  }
  CHECK(w.fault() == Fault::SensorJump, "Wackelkontakt nicht erkannt");
  // Kurzschluss
  ChannelGuard s; for (int i = 0; i < 4; i++) s.onMeasurement(NAN, false, true, true, 0.25f, gp);
  CHECK(s.fault() == Fault::SensorShort, "Kurzschluss nicht erkannt");
  CHECK(!s.acknowledge(gp), "Quittieren trotz Kurzschluss");
  for (int i = 0; i < 12; i++) s.onMeasurement(25, true, false, true, 0.25f, gp);
  CHECK(s.acknowledge(gp), "Quittieren nach Reparatur klappt nicht");
  // Übertemperatur
  ChannelGuard o; for (int i = 0; i < 100; i++) o.onMeasurement(40 + i * 0.2f, true, false, true, 0.25f, gp);
  CHECK(o.fault() == Fault::OverTemp, "Übertemperatur nicht ausgelöst");
  CHECK(!o.acknowledge(gp), "Quittieren bei Übertemperatur");
  // Keine Erwärmung trotz voller Leistung
  ChannelGuard n; for (int i = 0; i < 700; i++) { n.onMeasurement(20, true, false, true, 1, gp); n.onOutput(1.0f, 20, 25, 1, gp); }
  CHECK(n.fault() == Fault::NoRise, "keine Erwärmung nicht erkannt");
  // 12 h Dauerbetrieb
  ChannelGuard t; GuardParams tp; tp.noRiseSeconds = 0;
  for (int i = 0; i < 12 * 3600 + 10; i++) { t.onMeasurement(25, true, false, true, 1, tp); t.onOutput(0.3f, 25, 25, 1, tp); }
  CHECK(t.fault() == Fault::Timeout, "12-h-Abschaltung fehlt");
  CHECK(t.acknowledge(tp) && t.runSeconds() == 0, "Quittieren startet Laufzeit nicht neu");
}

int main(int argc, char** argv) {
  bool verbose = argc > 1;
  testNtc();
  testSchedule();
  testGuard();
  PidParams pp;  // Standardwerte aus der Firmware
  simulate("Standard 25 °C, Raum 18 °C", 25, 18, 18, pp, verbose);
  simulate("Standard 20 °C, Raum 18 °C", 20, 18, 18, pp, verbose);
  simulate("RA-4 48 °C, Raum 20 °C", 48, 20, 20, pp, verbose);
  // Schale wärmer als Sollwert: die Platte wird von oben mitgewärmt, kein Regelfehler
  simulate("25 °C, Schale startet mit 30 °C", 25, 18, 30, pp, verbose, 2.0);
  printf(fails ? "\n%d Fehler\n" : "\nAlle Tests bestanden\n", fails);
  return fails ? 1 : 0;
}
