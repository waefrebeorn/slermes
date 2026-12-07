"""twin for tools/skill_usage.py:_skills_dir."""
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
    PY_FN = "_skills_dir"
    C_FN = "_skills_dir"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        saved_home = getattr(mod, "get_hermes_home", None)
        try:
            if saved_home is not None:
                mod.get_hermes_home = lambda: td
            r = self._fn()
            return "ok" if str(r).replace("\\", "/").endswith("/skills") and str(td) in str(r) else "other:%s" % r
        finally:
            if saved_home is not None:
                mod.get_hermes_home = saved_home

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
