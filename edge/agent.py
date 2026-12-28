"""Generic output-device agent: registers with the hub and runs commands via a plugin.

Example:
    python agent.py --broker raspberrypi.local --id laptop-1 --name "My laptop" --plugin media_keys
"""
import argparse
import importlib
import json
import pathlib

import paho.mqtt.client as mqtt

PROTOCOL = json.loads(
    (pathlib.Path(__file__).resolve().parent.parent / "libs" / "protocol.json").read_text()
)
T = PROTOCOL["topics"]


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--broker", default="localhost")
    ap.add_argument("--port", type=int, default=1883)
    ap.add_argument("--id", required=True)
    ap.add_argument("--name", default=None)
    ap.add_argument("--type", default="laptop")
    ap.add_argument("--plugin", default="dummy")
    args = ap.parse_args()

    plugin = importlib.import_module(f"plugins.{args.plugin}")
    t_hello = T["device_hello"].format(id=args.id)
    t_status = T["device_status"].format(id=args.id)
    t_cmd = T["device_cmd"].format(id=args.id)
    hello = json.dumps(
        {"id": args.id, "type": args.type, "name": args.name or args.id, "caps": plugin.CAPS}
    )

    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id=f"ezband-{args.id}")
    client.will_set(t_status, "offline", qos=1, retain=True)

    def on_connect(c, userdata, flags, reason_code, properties):
        c.subscribe(t_cmd)
        c.publish(t_hello, hello, qos=1, retain=True)
        c.publish(t_status, "online", qos=1, retain=True)

    def on_message(c, userdata, msg):
        cmd = msg.payload.decode().strip()
        if cmd in plugin.CAPS:
            plugin.handle(cmd)

    client.on_connect = on_connect
    client.on_message = on_message
    client.connect(args.broker, args.port)
    client.loop_forever()


if __name__ == "__main__":
    main()
