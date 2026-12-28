"""Laptop plugin: simulates media keys with pynput."""
from pynput.keyboard import Controller, Key

_kb = Controller()

# No dedicated media key for seeking: arrow keys work in most players.
_KEYS = {
    "play_pause": Key.media_play_pause,
    "seek_fwd": Key.right,
    "seek_back": Key.left,
    "vol_up": Key.media_volume_up,
    "vol_down": Key.media_volume_down,
    "next": Key.media_next,
}

CAPS = list(_KEYS)


def handle(cmd: str) -> None:
    key = _KEYS.get(cmd)
    if key is not None:
        _kb.press(key)
        _kb.release(key)
