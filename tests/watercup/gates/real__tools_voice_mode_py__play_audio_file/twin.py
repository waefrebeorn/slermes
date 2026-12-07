"""twin for speech/voice/mode.py:play_audio_file."""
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
    PY_FN = "play_audio_file"
    C_FN = "play_audio_file"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("file_path") or "nope-missing.wav"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
