"""twin for speech/wake_word/listener.py:detector_frame_info."""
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
    PY_FN = "detector_frame_info"
    C_FN = "detector_frame_info"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_cd = getattr(mod, "_current_detector", None)
        try:
            if saved_cd is not None:
                mod._current_detector = lambda: None
            r = self._fn()
            return "%s|%s" % (r.get("sample_rate"), r.get("frame_length")) if isinstance(r, dict) else str(r)
        finally:
            if saved_cd is not None:
                mod._current_detector = saved_cd

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
