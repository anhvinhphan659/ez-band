#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include "config.h"
#include "state.h"
#include "classifier.h"

static WiFiClient wifi;
static PubSubClient mqtt(wifi);
static Adafruit_MPU6050 imu;
static StateMachine sm(LOCK_TIMEOUT_MS);

static float ring[WINDOW_SAMPLES][CHANNELS];
static uint32_t head = 0;      // next write index
static uint32_t filled = 0;    // valid samples, capped at WINDOW_SAMPLES
static uint32_t lastSample = 0;
static uint32_t lastInfer = 0;

static void connectNet() {
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    while (WiFi.status() != WL_CONNECTED) delay(200);
  }
  while (!mqtt.connected()) {
    if (!mqtt.connect("ezband-band")) delay(1000);
  }
}

static void publishState() {
  const char* s = sm.state() == BandState::Listening ? "LISTENING" : "LOCKED";
  mqtt.publish(TOPIC_STATE, s, true);  // retained
  digitalWrite(PIN_FEEDBACK, sm.state() == BandState::Listening ? HIGH : LOW);
}

static void publishCmd(const Prediction& p) {
  char buf[96];
  snprintf(buf, sizeof(buf), "{\"gesture\":\"%s\",\"conf\":%.2f,\"ts\":%lu}",
           GESTURE_NAMES[p.gesture], p.conf, (unsigned long)millis());
  mqtt.publish(TOPIC_CMD, buf);
}

static void sampleImu() {
  sensors_event_t a, g, t;
  imu.getEvent(&a, &g, &t);
  float* row = ring[head];
  row[0] = a.acceleration.x; row[1] = a.acceleration.y; row[2] = a.acceleration.z;
  row[3] = g.gyro.x;         row[4] = g.gyro.y;         row[5] = g.gyro.z;
  head = (head + 1) % WINDOW_SAMPLES;
  if (filled < WINDOW_SAMPLES) filled++;
}

// Copy ring buffer into a linear window, oldest first.
static void linearize(float* out) {
  for (uint32_t i = 0; i < WINDOW_SAMPLES; i++) {
    memcpy(out + i * CHANNELS, ring[(head + i) % WINDOW_SAMPLES], sizeof(float) * CHANNELS);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_FEEDBACK, OUTPUT);
  if (!imu.begin()) { Serial.println("MPU6050 not found"); while (true) delay(1000); }
  imu.setAccelerometerRange(MPU6050_RANGE_8_G);
  imu.setGyroRange(MPU6050_RANGE_500_DEG);
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  connectNet();
  publishState();
}

void loop() {
  connectNet();
  mqtt.loop();
  uint32_t now = millis();

  if (sm.tick(now)) publishState();

  if (now - lastSample >= SAMPLE_PERIOD_MS) {
    lastSample = now;
    sampleImu();
  }

  if (filled == WINDOW_SAMPLES && now - lastInfer >= STRIDE_MS) {
    lastInfer = now;
    static float window[WINDOW_SAMPLES * CHANNELS];
    linearize(window);
    Prediction p = classify(window, WINDOW_SAMPLES);
    if (p.gesture == G_IDLE || p.conf <= CONF_THRESHOLD) return;

    if (p.gesture == G_SHAKE) {
      sm.onShake(now);
      publishState();
    } else if (sm.state() == BandState::Listening) {
      publishCmd(p);
      sm.onCommand(now);
    } else {
      return;  // locked: ignore
    }
    filled = 0;  // clear so one motion is not counted twice
  }
}
