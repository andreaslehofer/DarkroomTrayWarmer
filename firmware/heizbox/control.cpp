#include "control.h"
#include <Wire.h>
#include <esp_task_wdt.h>
#include "config.h"

namespace control {

static SemaphoreHandle_t g_mutex;
static Settings g_set;
static Controller g_ctl;

// Fahrplan für die Heizungs-Task (eigene, sehr kurze Sperre)
static portMUX_TYPE g_schedMux = portMUX_INITIALIZER_UNLOCKED;
static Schedule g_sched;
static volatile uint32_t g_schedStamp = 0;

static bool g_dirty = false;
static uint32_t g_dirtySince = 0;

void lock() { xSemaphoreTakeRecursive(g_mutex, portMAX_DELAY); }
void unlock() { xSemaphoreGiveRecursive(g_mutex); }
Settings& settings() { return g_set; }
const SystemStatus& status() { return g_ctl.st; }

Settings settingsCopy() { lock(); Settings s = g_set; unlock(); return s; }
SystemStatus statusCopy() { lock(); SystemStatus s = g_ctl.st; unlock(); return s; }

void markDirty() {
  lock();
  g_dirty = true;
  g_dirtySince = millis();
  unlock();
}

void saveIfDue() {
  lock();
  bool due = g_dirty && millis() - g_dirtySince > 5000;
  Settings copy;
  if (due) { copy = g_set; g_dirty = false; }
  unlock();
  if (due) settingsSave(copy);
}

void setSetpoint(int ch, float sp) {
  if (ch < 0 || ch >= NCH) return;
  lock();
  g_set.setpoint[ch] = sp;
  g_set.sanitize();
  unlock();
  markDirty();
}

void setEnabled(int ch, bool en) {
  if (ch < 0 || ch >= NCH) return;
  lock();
  if (en && !g_set.enabled[ch]) g_ctl.onEnable(ch);
  g_set.enabled[ch] = en;
  unlock();
  markDirty();
}

void setMaxPower(int ch, float frac) {
  if (ch < 0 || ch >= NCH) return;
  lock();
  g_set.maxPower[ch] = frac;
  g_set.sanitize();
  unlock();
  markDirty();
}

bool acknowledge(int ch) {
  lock();
  bool ok = g_ctl.acknowledge(ch, g_set);
  unlock();
  return ok;
}

// ------------------------------------------------------------ ADS1115
static bool adsWrite(uint8_t reg, uint16_t v) {
  Wire.beginTransmission(ADS_ADDR);
  Wire.write(reg);
  Wire.write(v >> 8);
  Wire.write(v & 0xFF);
  return Wire.endTransmission() == 0;
}

static bool adsRead(uint8_t reg, uint16_t& v) {
  Wire.beginTransmission(ADS_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom((int)ADS_ADDR, 2) != 2) return false;
  v = (uint16_t)Wire.read() << 8;
  v |= Wire.read();
  return true;
}

// Einzelmessung AINch gegen GND, ±4,096 V, 128 SPS. Ergebnis in Volt.
static bool adsMeasure(int ch, float& volts) {
  uint16_t cfg = 0x8000                    // Messung starten
                 | ((4 + ch) << 12)        // MUX: AINx gegen GND
                 | (1 << 9)                // PGA ±4,096 V
                 | (1 << 8)                // Einzelmessung
                 | (4 << 5)                // 128 SPS
                 | 0x0003;                 // Komparator aus
  if (!adsWrite(0x01, cfg)) return false;
  delay(8);
  uint16_t st = 0;
  for (int i = 0; i < 10; i++) {
    if (!adsRead(0x01, st)) return false;
    if (st & 0x8000) break;  // fertig
    delay(1);
  }
  if (!(st & 0x8000)) return false;
  uint16_t raw;
  if (!adsRead(0x00, raw)) return false;
  volts = (int16_t)raw * 4.096f / 32768.0f;
  return true;
}

// ------------------------------------------------------------ Tasks
static void heaterTask(void*) {
  esp_task_wdt_add(NULL);
  bool state[NCH] = {false, false, false, false};
  TickType_t last = xTaskGetTickCount();
  for (;;) {
    vTaskDelayUntil(&last, pdMS_TO_TICKS(PWM_TICK_MS));
    esp_task_wdt_reset();
    uint32_t now = millis();
    float phase = (now % PWM_WINDOW_MS) / (float)PWM_WINDOW_MS;
    Schedule s;
    uint32_t stamp;
    portENTER_CRITICAL(&g_schedMux);
    s = g_sched;
    stamp = g_schedStamp;
    portEXIT_CRITICAL(&g_schedMux);
    bool stale = stamp == 0 || now - stamp > SCHEDULE_STALE_MS;
    for (int i = 0; i < NCH; i++) {
      bool on = !stale && scheduleIsOn(s, i, phase);
      if (on != state[i]) {
        digitalWrite(PIN_HEAT[i], on ? HIGH : LOW);
        state[i] = on;
      }
    }
  }
}

static void controlTask(void*) {
  esp_task_wdt_add(NULL);
  TickType_t last = xTaskGetTickCount();
  uint32_t lastControl = 0;
  int adcFailStreak = 0;
  const float dtMeas = MEASURE_PERIOD_MS / 1000.0f;
  for (;;) {
    vTaskDelayUntil(&last, pdMS_TO_TICKS(MEASURE_PERIOD_MS));
    esp_task_wdt_reset();

    // Messen ohne Sperre (I2C dauert ~40 ms)
    float volts[NCH];
    bool ok[NCH];
    bool adcOk = true;
    for (int i = 0; i < NCH; i++) {
      ok[i] = adsMeasure(i, volts[i]);
      if (!ok[i]) adcOk = false;
    }
    if (!adcOk) {
      if (++adcFailStreak == 3) {  // Bus neu starten
        Wire.end();
        Wire.begin(PIN_SDA, PIN_SCL, 100000);
      }
    } else {
      adcFailStreak = 0;
    }

    lock();
    g_ctl.measure(volts, ok, g_set, dtMeas);

    uint32_t now = millis();
    if (now - lastControl >= CONTROL_PERIOD_MS || lastControl == 0) {
      float dt = lastControl == 0 ? 1.0f : (now - lastControl) / 1000.0f;
      lastControl = now;
      Schedule sched;
      g_ctl.regulate(g_set, dt, sched);
      g_ctl.st.uptime = now / 1000;
      portENTER_CRITICAL(&g_schedMux);
      g_sched = sched;
      g_schedStamp = millis() | 1;
      portEXIT_CRITICAL(&g_schedMux);
    }
    unlock();
  }
}

void begin() {
  // Zuerst: Heizungen sicher aus
  for (int i = 0; i < NCH; i++) {
    digitalWrite(PIN_HEAT[i], LOW);
    pinMode(PIN_HEAT[i], OUTPUT);
    digitalWrite(PIN_HEAT[i], LOW);
  }
  g_mutex = xSemaphoreCreateRecursiveMutex();
  memset(&g_sched, 0, sizeof g_sched);
  settingsLoad(g_set);

  Wire.begin(PIN_SDA, PIN_SCL, 100000);
  Wire.setTimeOut(20);

  esp_task_wdt_config_t cfg = {};
  cfg.timeout_ms = WATCHDOG_S * 1000;
  cfg.idle_core_mask = 0;
  cfg.trigger_panic = true;  // Neustart; die Pulldowns schalten die Heizungen dabei ab
  if (esp_task_wdt_reconfigure(&cfg) != ESP_OK) esp_task_wdt_init(&cfg);

  xTaskCreatePinnedToCore(heaterTask, "heater", 3072, nullptr, 6, nullptr, 1);
  xTaskCreatePinnedToCore(controlTask, "control", 4096, nullptr, 5, nullptr, 1);
}

}  // namespace control
