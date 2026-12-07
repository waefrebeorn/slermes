"""twin for speech/wake_word/listener.py:feed_audio."""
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
    PY_FN = "feed_audio"
    C_FN = "feed_audio"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        owner = object()
        det = types.SimpleNamespace(external_audio=False)
        saved_det = getattr(mod, "_detector", None)
        saved_owner = getattr(mod, "_detector_owner", None)
        try:
            if hasattr(mod, "_detector"):
                mod._detector = det
            if hasattr(mod, "_detector_owner"):
                mod._detector_owner = owner
            return str(self._fn(owner=owner, pcm_int16=fx.get("pcm_int16") or [0]))
        finally:
            if hasattr(mod, "_detector"):
                mod._detector = saved_det
            if hasattr(mod, "_detector_owner"):
                mod._detector_owner = saved_owner

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
