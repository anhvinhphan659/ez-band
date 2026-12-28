#pragma once
#include <stdint.h>

// LOCKED ignores every gesture except shake. LISTENING accepts commands
// and falls back to LOCKED after timeoutMs without a command.
enum class BandState { Locked, Listening };

class StateMachine {
 public:
  explicit StateMachine(uint32_t timeoutMs) : timeoutMs_(timeoutMs) {}

  BandState state() const { return state_; }

  // Toggle on shake. Always changes state.
  void onShake(uint32_t now) {
    if (state_ == BandState::Locked) {
      state_ = BandState::Listening;
      lastActive_ = now;
    } else {
      state_ = BandState::Locked;
    }
  }

  // Call when a command was sent, to restart the timeout.
  void onCommand(uint32_t now) { lastActive_ = now; }

  // Returns true if the state changed because of the timeout.
  bool tick(uint32_t now) {
    if (state_ == BandState::Listening && now - lastActive_ >= timeoutMs_) {
      state_ = BandState::Locked;
      return true;
    }
    return false;
  }

 private:
  BandState state_ = BandState::Locked;
  uint32_t lastActive_ = 0;
  uint32_t timeoutMs_;
};
