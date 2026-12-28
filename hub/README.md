# hub

Runs on the Raspberry Pi with Mosquitto and Node-RED.

1. Set `EZBAND_HUB_DIR` to this directory for the Node-RED process (e.g. in its systemd unit).
2. Import `flows.json` in Node-RED and deploy.
3. Point the `local` MQTT broker config at your Mosquitto if it is not `localhost:1883`.

Test without hardware:

```bash
python3 tools/fake_band.py wave2 --broker raspberrypi.local
```

- `mapping.json`: gesture -> standard command.
- `drivers/`: stand-ins for devices that cannot run code (phone Bluetooth HID, TV IR). Empty for now.
- The registry (`devices`, `active`) lives in Node-RED global context; the first device online becomes active.
