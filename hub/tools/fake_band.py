"""Fake band for testing hub/edge without hardware.

    python fake_band.py wave2
    python fake_band.py flick_up --broker raspberrypi.local
"""
import argparse
import json
import time

import paho.mqtt.publish as publish

ap = argparse.ArgumentParser()
ap.add_argument("gesture")
ap.add_argument("--broker", default="localhost")
ap.add_argument("--conf", type=float, default=0.95)
a = ap.parse_args()

publish.single(
    "ezband/cmd",
    json.dumps({"gesture": a.gesture, "conf": a.conf, "ts": int(time.time() * 1000) % 2**32}),
    hostname=a.broker,
)
