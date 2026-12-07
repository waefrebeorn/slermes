"""twin for gateway/relay/adapter.py:_with_format_hints_for_platform."""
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
    PY_FN = "_with_format_hints_for_platform"
    C_FN = "_with_format_hints_for_platform"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        R = object.__new__(_Sub)
        neg = fx.get("negotiated_label")
        R._negotiated_descriptor = lambda platform: types.SimpleNamespace(label=neg) if neg is not None else None
        R.descriptor = types.SimpleNamespace(label=fx.get("scalar_label"), platform=fx.get("scalar_platform"))
        seen = {}
        def _fake_stamp(descriptor, platform, metadata):
            seen.update(label=getattr(descriptor, "label", None), platform=platform)
            return metadata
        R._stamp_format_hints = _fake_stamp
        R._with_format_hints_for_platform(fx.get("platform_value") or "", fx.get("metadata"))
        return seen.get("label") or "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
