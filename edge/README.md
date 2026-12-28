# edge

Generic agent for output devices that can run code.

```bash
pip install -r requirements.txt
python agent.py --broker raspberrypi.local --id laptop-1 --plugin media_keys
python agent.py --id test --plugin dummy      # prints commands, no pynput needed
```

A plugin is a module in `plugins/` exposing `CAPS` (supported commands) and `handle(cmd)`.
