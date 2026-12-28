#pragma once
#include <stdint.h>
#include "secrets.h"

// Sampling / windowing (see CLAUDE.md)
constexpr uint32_t SAMPLE_HZ = 100;
constexpr uint32_t SAMPLE_PERIOD_MS = 1000 / SAMPLE_HZ;
constexpr uint32_t WINDOW_MS = 1500;
constexpr uint32_t STRIDE_MS = 200;
constexpr uint32_t WINDOW_SAMPLES = WINDOW_MS / SAMPLE_PERIOD_MS;  // 150
constexpr uint32_t CHANNELS = 6;  // ax ay az gx gy gz

// Decision
constexpr float CONF_THRESHOLD = 0.85f;
constexpr uint32_t LOCK_TIMEOUT_MS = 7000;

// Pins
constexpr int PIN_FEEDBACK = 2;  // LED (or vibration motor driver)

// Topics: keep in sync with libs/protocol.json
#define TOPIC_CMD "ezband/cmd"
#define TOPIC_STATE "ezband/state"
