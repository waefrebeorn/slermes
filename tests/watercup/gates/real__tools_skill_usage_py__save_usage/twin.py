"""twin for tools/skill_usage.py:save_usage."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/skill_usage.py"
    PY_FN = "save_usage"
    C_FN = "save_usage"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp()) / "u.json"
        calls = []
        saved_uf = getattr(mod, "_usage_file", None)
        saved_aw = getattr(mod, "atomic_write_text", None)
        try:
            if saved_uf is not None:
                mod._usage_file = lambda: td
            if saved_aw is not None:
                mod.atomic_write_text = lambda path, text, tmp_prefix=None, **kw: calls.append(str(path))
            r = self._fn(fx.get("data") or {"s1": {"x": 1}})
            return str(r)
        finally:
            if saved_uf is not None:
                mod._usage_file = saved_uf
            if saved_aw is not None:
                mod.atomic_write_text = saved_aw

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
