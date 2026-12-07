"""twin for tools/skill_usage.py:load_usage."""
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
    PY_FN = "load_usage"
    C_FN = "load_usage"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp()) / "missing.json"
        saved_uf = getattr(mod, "_usage_file", None)
        try:
            if saved_uf is not None:
                mod._usage_file = lambda: td
            return "count:%d" % len(self._fn())
        finally:
            if saved_uf is not None:
                mod._usage_file = saved_uf

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
