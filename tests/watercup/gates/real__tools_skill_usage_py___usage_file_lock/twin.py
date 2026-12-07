"""twin for tools/skill_usage.py:_usage_file_lock."""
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
    PY_FN = "_usage_file_lock"
    C_FN = "_usage_file_lock"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        calls = []
        saved_sd = getattr(mod, "_skills_dir", None)
        saved_lock = getattr(mod, "skill_file_lock", None)
        try:
            if saved_sd is not None:
                mod._skills_dir = lambda: td
            if saved_lock is not None:
                mod.skill_file_lock = lambda path: calls.append(str(path)) or "lock-obj"
            r = self._fn()
            return "locked" if calls and calls[0].endswith(".usage.json.lock") else "other:%s" % calls
        finally:
            if saved_sd is not None:
                mod._skills_dir = saved_sd
            if saved_lock is not None:
                mod.skill_file_lock = saved_lock

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
