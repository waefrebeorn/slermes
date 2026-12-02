"""Pure helpers: no network, no subprocesses, no filesystem writes."""
import os

PREFIX = os.environ.get("CASE1_PREFIX", "log")


def format_line(message):
    return f"[{PREFIX}] {message.strip()}"
