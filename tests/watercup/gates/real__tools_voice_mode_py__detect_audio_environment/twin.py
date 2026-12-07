"""twin for speech/voice/mode.py:detect_audio_environment."""
import json
import os
import sys
import tempfile
import threading
import time
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "speech/voice/mode.py"
    PY_FN = "detect_audio_environment"
    C_FN = "detect_audio_environment"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {}
        for attr, val in {
            "_termux_microphone_command": lambda: None,
            "_termux_api_app_installed": lambda: False,
            "_pulse_socket_reachable": lambda: False,
            "_probe_audio_libraries": lambda warnings, notices, **kw: None,
        }.items():
            saved[attr] = getattr(mod, attr, None)
            if saved[attr] is not None:
                setattr(mod, attr, val)
        for k in ("PULSE_SERVER", "PIPEWIRE_REMOTE", "SSH_CLIENT", "SSH_TTY", "SSH_CONNECTION"):
            os.environ.pop(k, None)
        try:
            r = self._fn()
            return "%s|%d|%d" % (str(r.get("available")), len(r.get("warnings") or []), len(r.get("notices") or [])) if isinstance(r, dict) else str(r)
        finally:
            for attr, old in saved.items():
                if old is not None:
                    setattr(mod, attr, old)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
