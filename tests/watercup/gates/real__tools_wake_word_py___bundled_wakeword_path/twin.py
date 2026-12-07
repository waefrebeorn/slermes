"""twin for speech/wake_word/listener.py:_bundled_wakeword_path."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "speech/wake_word/listener.py"
    PY_FN = "_bundled_wakeword_path"
    C_FN = "_bundled_wakeword_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = str(self._fn()).replace("\\", "/")
        return "ok" if r.endswith("wakewords/hey_hermes.tflite") else "other:%s" % r

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
