"""twin for speech/wake_word/listener.py:get_input_device_status."""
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
    PY_FN = "get_input_device_status"
    C_FN = "get_input_device_status"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_cd = getattr(mod, "_current_detector", None)
        saved_desc = getattr(mod, "_describe_input_device", None)
        try:
            if saved_cd is not None:
                mod._current_detector = lambda: None
            if saved_desc is not None:
                mod._describe_input_device = lambda sel=None, sd=None: {"sel": sel}
            r = self._fn(fx.get("cfg") or {"input_device": 3})
            return str(r.get("sel")) if isinstance(r, dict) else str(r)
        finally:
            if saved_cd is not None:
                mod._current_detector = saved_cd
            if saved_desc is not None:
                mod._describe_input_device = saved_desc

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
