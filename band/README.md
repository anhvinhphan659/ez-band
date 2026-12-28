# band

ESP32 + MPU6050 firmware (PlatformIO).

```bash
cp src/secrets.example.h src/secrets.h   # fill in WiFi and broker
pio run -t upload
```

- `src/classifier.h`: stub that always returns `idle`; replace with the Edge Impulse library.
- `src/state.h`: LOCKED/LISTENING state machine (no Arduino dependency).
- `src/config.h`: sampling, threshold, timeout, pins. Gesture order in `classifier.h` must match `libs/protocol.json`.
