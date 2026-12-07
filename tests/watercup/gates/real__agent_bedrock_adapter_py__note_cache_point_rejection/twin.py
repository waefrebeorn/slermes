"""twin for agent/bedrock_adapter.py:note_cache_point_rejection."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/bedrock_adapter.py"
    PY_FN = "note_cache_point_rejection"
    C_FN = "note_cache_point_rejection"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        rejections = getattr(mod, "_CACHE_POINT_REJECTIONS", None)
        saved = dict(rejections) if isinstance(rejections, dict) else None
        try:
            r = self._fn(fx.get("model_id") or "M1", fx.get("placement") or "tools")
            recorded = sorted(rejections.get("m1", ())) if isinstance(rejections, dict) else []
            return ",".join(recorded)
        finally:
            if isinstance(rejections, dict) and saved is not None:
                rejections.clear()
                rejections.update(saved)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
