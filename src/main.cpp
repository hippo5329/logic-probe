#include <Arduino.h>
#include <esp_timer.h>

#ifndef PROBE_IN_PIN
#define PROBE_IN_PIN 8
#endif

#ifndef PROBE_DIV_PIN
#define PROBE_DIV_PIN 9
#endif

#ifndef RGB_LED_PIN
#define RGB_LED_PIN 48
#endif

static constexpr int64_t PULSE_HOLD_US = 60000;  // 60 ms pulse stretch
static constexpr uint32_t HIZ_SETTLE_US = 10;    // 10 us pull-up probe window
static constexpr uint32_t DISCHARGE_US = 5;      // 5 us return to divider GND

enum class ProbeState : uint8_t {
  Unknown = 0,
  Pulse,
  High,
  Low,
  Floating,
};

static volatile int64_t g_lastEdgeUs = -PULSE_HOLD_US;
static volatile bool g_inHiZCheck = false;

void IRAM_ATTR onProbeEdge() {
  if (!g_inHiZCheck) {
    g_lastEdgeUs = esp_timer_get_time();
  }
}

static void setLed(ProbeState state) {
  switch (state) {
    case ProbeState::Pulse:
      neopixelWrite(RGB_LED_PIN, 0, 0, 64);  // Blue
      break;
    case ProbeState::High:
      neopixelWrite(RGB_LED_PIN, 0, 64, 0);  // Red (GRB-swapped WS2812)
      break;
    case ProbeState::Low:
      neopixelWrite(RGB_LED_PIN, 64, 0, 0);  // Green (GRB-swapped WS2812)
      break;
    case ProbeState::Floating:
      neopixelWrite(RGB_LED_PIN, 12, 12, 12);  // Dim White
      break;
    default:
      neopixelWrite(RGB_LED_PIN, 0, 0, 0);
      break;
  }
}

static const char* stateName(ProbeState state) {
  switch (state) {
    case ProbeState::Pulse:
      return "PULSE (Blue)";
    case ProbeState::High:
      return "HIGH (Red)";
    case ProbeState::Low:
      return "LOW (Green)";
    case ProbeState::Floating:
      return "HI-Z / FLOATING (Dim White)";
    default:
      return "UNKNOWN";
  }
}

static ProbeState sampleProbe() {
  // Always keep GPIO 9 at OUTPUT LOW first so the 10k/20k divider is active for 5V safety.
  if (digitalRead(PROBE_IN_PIN) == HIGH) {
    // Static HIGH (3.3V or 5V): skip Hi-Z check to keep 20k divider GND locked.
    if ((esp_timer_get_time() - g_lastEdgeUs) < PULSE_HOLD_US) {
      return ProbeState::Pulse;
    }
    return ProbeState::High;
  }

  // GPIO 8 is LOW: briefly test with GPIO 9 as INPUT_PULLUP to distinguish driven LOW vs Hi-Z.
  g_inHiZCheck = true;
  pinMode(PROBE_DIV_PIN, INPUT_PULLUP);
  delayMicroseconds(HIZ_SETTLE_US);
  int pulledVal = digitalRead(PROBE_IN_PIN);
  pinMode(PROBE_DIV_PIN, OUTPUT);
  digitalWrite(PROBE_DIV_PIN, LOW);
  delayMicroseconds(DISCHARGE_US);
  g_inHiZCheck = false;

  if ((esp_timer_get_time() - g_lastEdgeUs) < PULSE_HOLD_US) {
    return ProbeState::Pulse;
  }
  return (pulledVal == HIGH) ? ProbeState::Floating : ProbeState::Low;
}

void setup() {
  Serial.begin(115200);

  pinMode(PROBE_DIV_PIN, OUTPUT);
  digitalWrite(PROBE_DIV_PIN, LOW);

  pinMode(PROBE_IN_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(PROBE_IN_PIN), onProbeEdge, CHANGE);

  setLed(ProbeState::Unknown);
  Serial.printf("ESP32-S3 Logic Probe ready (IN=GPIO%d, DIV=GPIO%d, LED=GPIO%d)\n",
                PROBE_IN_PIN, PROBE_DIV_PIN, RGB_LED_PIN);
}

void loop() {
  static ProbeState lastState = ProbeState::Unknown;

  ProbeState state = sampleProbe();
  if (state != lastState) {
    setLed(state);
    Serial.println(stateName(state));
    lastState = state;
  }

  delay(2);
}
