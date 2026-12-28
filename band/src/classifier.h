#pragma once
#include <stddef.h>

// Order must match "gestures" in libs/protocol.json.
enum Gesture {
  G_SHAKE, G_WAVE2, G_FLICK_LEFT, G_FLICK_RIGHT,
  G_FLICK_UP, G_FLICK_DOWN, G_CIRCLE, G_IDLE, G_COUNT
};

static const char* const GESTURE_NAMES[G_COUNT] = {
  "shake", "wave2", "flick_left", "flick_right",
  "flick_up", "flick_down", "circle", "idle"
};

struct Prediction {
  Gesture gesture;
  float conf;
};

// window: WINDOW_SAMPLES x CHANNELS floats, oldest sample first.
// TODO: replace the stub with the Edge Impulse exported library.
inline Prediction classify(const float* window, size_t samples) {
  (void)window; (void)samples;
  return {G_IDLE, 1.0f};
}
