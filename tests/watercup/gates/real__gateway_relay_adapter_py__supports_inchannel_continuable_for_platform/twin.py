"""twin for gateway/relay/adapter.py:supports_inchannel_continuable_for_platform."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/relay/adapter.py"
    PY_FN = "supports_inchannel_continuable_for_platform"
    C_FN = "supports_inchannel_continuable_for_platform"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        R = object.__new__(_Sub)
        neg = types.SimpleNamespace(supports_inchannel_continuable=bool(fx.get("negotiated_bit"))) if fx.get("has_negotiated") else None
        R._negotiated_descriptor = lambda platform: neg
        R.supports_inchannel_continuable = bool(fx.get("scalar_bit"))
        return "1" if R.supports_inchannel_continuable_for_platform(fx.get("platform")) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
