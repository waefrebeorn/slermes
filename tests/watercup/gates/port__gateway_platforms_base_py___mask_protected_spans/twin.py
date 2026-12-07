"""twin for gateway/platforms/base.py:_mask_protected_spans."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/base.py"
    PY_FN = "_mask_protected_spans"
    C_FN = "gw_mask_protected_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_validate = mod.validate_media_delivery_path
        try:
            mod.validate_media_delivery_path = lambda p, session_key="": p if fx.get("inline_validates") else None
            return mod.BasePlatformAdapter._mask_protected_spans(fx.get("content") or "")
        finally:
            mod.validate_media_delivery_path = saved_validate

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
