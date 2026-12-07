"""twin for speech/voice/mode.py:_synth_thinking_blip."""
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
    PY_FN = "_synth_thinking_blip"
    C_FN = "_synth_thinking_blip"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        class _A:
            def __init__(self, v=0.0):
                self.v = v
            def __rmul__(self, o):
                return _A(self.v * o) if isinstance(o, (int, float)) else _A(self.v)
            def __mul__(self, o):
                return _A(self.v * o) if isinstance(o, (int, float)) else _A(self.v)
            def __add__(self, o):
                return _A(self.v + getattr(o, "v", 0))
            def __truediv__(self, o):
                return _A(self.v / o)
            def __setitem__(self, i, v):
                return None
            def __neg__(self):
                return _A(-self.v)
            def __rsub__(self, o):
                return _A(o - self.v)
            def astype(self, t):
                return "int16-array"
        fake_np = types.ModuleType("numpy")
        fake_np.linspace = lambda *a, **kw: _A(0.0)
        fake_np.pi = 3.14159
        fake_np.cumsum = lambda x: x
        fake_np.sin = lambda x: x
        fake_np.ones = lambda n: _A(1.0)
        fake_np.exp = lambda x: x
        fake_np.int16 = "int16"
        mod = self._mod
        saved = getattr(mod, "_get_beep_volume", None)
        try:
            if saved is not None:
                mod._get_beep_volume = lambda: 0.3
            r = self._fn(fake_np, 440.0)
            return "value:%s" % type(r).__name__
        finally:
            if saved is not None:
                mod._get_beep_volume = saved


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
