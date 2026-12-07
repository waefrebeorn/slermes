"""twin for speech/voice/mode.py:play_beep."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "speech/voice/mode.py"
    PY_FN = "play_beep"
    C_FN = "play_beep"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        fake_np = types.ModuleType("numpy")
        fake_np.zeros = lambda n, dtype=None: [0] * int(n)
        fake_np.int16 = "int16"
        fake_np.sin = lambda x: x
        fake_np.concatenate = lambda parts: parts
        saved_np = sys.modules.get("numpy")
        saved_play = getattr(mod, "_play_int16_via_tempfile", None)
        saved_wav = getattr(mod, "_write_wav_frames", None)
        try:
            sys.modules["numpy"] = fake_np
            if saved_play is not None:
                mod._play_int16_via_tempfile = lambda audio, rate: None
            if saved_wav is not None:
                mod._write_wav_frames = lambda *a: None
            r = self._fn()
            return "returned" if r is None else "value"
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        finally:
            if saved_np is None:
                sys.modules.pop("numpy", None)
            else:
                sys.modules["numpy"] = saved_np
            if saved_play is not None:
                mod._play_int16_via_tempfile = saved_play
            if saved_wav is not None:
                mod._write_wav_frames = saved_wav

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
