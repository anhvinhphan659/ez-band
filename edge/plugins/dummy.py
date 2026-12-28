"""Prints commands. For testing without a real device."""
CAPS = ["play_pause", "seek_fwd", "seek_back", "vol_up", "vol_down", "next"]


def handle(cmd: str) -> None:
    print(f"[dummy] {cmd}")
