"""twin for speech/wake_word/listener.py:_resample_audio_frame."""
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
    PY_FN = "_resample_audio_frame"
    C_FN = "_resample_audio_frame"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import numpy as _np
        except Exception:
            return "no-numpy"
        frame = _np.array(fx.get("frame") or [1, 2, 3, 4], dtype=_np.float64)
        r = self._fn(_np, frame, int(fx.get("output_length") or 4))
        return "len:%d" % len(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
