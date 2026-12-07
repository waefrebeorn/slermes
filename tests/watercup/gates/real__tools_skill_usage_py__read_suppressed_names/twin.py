"""twin for tools/skill_usage.py:read_suppressed_names."""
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
    PY_FN = "read_suppressed_names"
    C_FN = "read_suppressed_names"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        (td / ".curator_suppressed").write_text(fx.get("content") or "s1\n# comment\ns2\n")
        saved_sd = getattr(mod, "_skills_dir", None)
        try:
            if saved_sd is not None:
                mod._skills_dir = lambda: td
            return ",".join(sorted(self._fn()))
        finally:
            if saved_sd is not None:
                mod._skills_dir = saved_sd

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
