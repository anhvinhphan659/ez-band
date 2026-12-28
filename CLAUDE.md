# ez-band

Course project for "Artificial Intelligence of Things" (AIoT): controlling devices with wrist gestures.
The user wears a wristband (ESP32 + MPU6050), performs a gesture, and a device responds (play/pause, seek, volume, next video).
The presentation slides are the source of the requirements; they go in `docs/` once added.

> Status: skeleton only. `band/classifier.h` is a stub (always `idle`) until the Edge Impulse model is exported; `hub/drivers/` and `ml/` are empty.
> Documentation is in English. Team communication may be in Vietnamese.

## Overall flow

```
band (ESP32+MPU6050) --WiFi/MQTT--> hub (Raspberry Pi) --MQTT/BT/IR--> output devices
  recognizes gestures on-device      Mosquitto + Node-RED                laptop, phone, TV...
  sends only the gesture name        device registry, routing            receive standard commands
```

Principle: the band only knows **gestures**; devices only know **standard commands**; the hub is the only place that knows the mapping between the two and which devices are present. Adding a new device must never require changes to `band/`.

## Directory layout

| Directory | Role | Runs on |
|---|---|---|
| `libs/` | Shared. `libs/protocol.json` is the **single source of truth** for gesture labels, standard commands, MQTT topics, and message schemas | everywhere (read-only) |
| `band/` | ESP32 firmware (PlatformIO, C++) | wristband |
| `hub/` | Node-RED flows (`flows.json`), gesture→command table (`mapping.json`), `drivers/` for devices that cannot run code, `tools/fake_band.py` | Raspberry Pi |
| `edge/` | Generic agent for output devices that can run code (`agent.py`, `plugins/`, e.g. `media_keys` for laptops) | laptop, other machines |
| `ml/` | Data collection, baselines (threshold rules, Random Forest), evaluation (confusion matrix, unseen users) | PC, **not on the Pi** |
| `docs/` | Documentation, slides | - |

## Contract (`libs/protocol.json`)

- **Gestures** (8 classes, also the 8 model labels):
  `shake, wave2, flick_left, flick_right, flick_up, flick_down, circle, idle`
- **Standard commands:** `play_pause, seek_fwd, seek_back, vol_up, vol_down, next`
- **Gesture -> command mapping** lives in the hub (`hub/mapping.json`), not in the firmware:
  `wave2 -> play_pause`, `flick_right/left -> seek_fwd/back`, `flick_up/down -> vol_up/down`, `circle -> next`.
  `shake` only toggles the locked/listening state on the band and never reaches the hub. `idle` is never sent.
- **MQTT topics:**
  - `ezband/cmd`: band -> hub. Payload `{"gesture","conf","ts"}`.
  - `ezband/state`: the band reports `LOCKED` / `LISTENING`.
  - `ezband/dev/<id>/hello` (retained): a device registers itself with `{"id","type","name","caps":[standard commands...]}`.
  - `ezband/dev/<id>/status`: `online`/`offline`; the device sets `offline` as its Last Will.
  - `ezband/dev/<id>/cmd`: hub -> device, one standard command.

To change a label, command, or topic, edit `libs/protocol.json` first, then update the parts that read it.

## band (firmware)

- MPU6050 over I2C: 3-axis acceleration + 3-axis angular rate = 6 channels, 100 Hz.
- Sliding window of 1.5 s, inference every 0.2 s (small 1D-CNN trained with Edge Impulse, exported as a library that runs on the ESP32).
- Send only when confidence is **> 0.85**; clear the buffer after sending so one motion is not counted twice.
- The state machine runs **on the band**: `LOCKED` (ignore all gestures, wait for `shake`) <-> `LISTENING`. Auto-lock after **7 seconds** without a command (initial value, to be tuned in real tests). Vibration or LED shows the state.
- Raw data is never sent over the network (saves battery, lowers latency).

## hub (Raspberry Pi: 16 GB microSD, 4 GB RAM)

- Mosquitto is the MQTT broker; Node-RED (already installed) is the router. Do not write a separate Python service for the hub if Node-RED can do the job.
- **Device registry:** listens to `hello`/`status` and keeps them in Node-RED global context (`devices`, `active`); adding a device needs no flow changes. The first device to come online becomes `active`.
- **Target device:** an `active` field, chosen manually on the Node-RED Dashboard (choosing by gesture comes later).
- **Capability filter:** only send commands listed in the device's `caps`; unsupported commands are dropped and logged.
- **Two kinds of device, one registration format:**
  - devices that can run code (laptop...): `edge/agent.py` registers itself;
  - devices that cannot run code: `hub/drivers/` registers on their behalf (phone via Bluetooth HID, TV via infrared or HDMI-CEC). The TV part is unverified and depends on the TV brand.
- Limited Pi resources: no model training, no raw data stored on the Pi, prefer lightweight libraries.

## ml

- Data is collected per person and per class; the `idle` class covers typing, holding a cup, scratching the head, etc.
- Compare the CNN with threshold rules and Random Forest to show the CNN is worth using.
- Metrics to measure: accuracy, latency, number of false triggers, and results on people not in the training data.
- `wave2` and `flick_*` are easily confused: check with a confusion matrix and change the gesture if they mix too often.
- Raw data is not committed to git (keep it outside the repo or use git-lfs).

## Working conventions

- Planned split: Vinh works on `band/` + `ml/`; Trung works on `hub/` + `edge/`. The two sides meet only at `libs/protocol.json`.
- `hub/` and `edge/` can be tested without hardware using a script that fakes the band and publishes to `ezband/cmd`.
- Keep the repo small: no large binaries, raw data, or build output.
- Do not create directories or files beyond what is needed now; update the "Directory layout" table when reality differs from the plan.
