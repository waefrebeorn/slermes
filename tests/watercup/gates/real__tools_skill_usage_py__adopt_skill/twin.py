"""twin for tools/skill_usage.py:adopt_skill."""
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
    PY_FN = "adopt_skill"
    C_FN = "adopt_skill"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_prot = getattr(mod, "is_protected_builtin", None)
        try:
            if saved_prot is not None:
                mod.is_protected_builtin = lambda name: True
            ok, msg = self._fn(fx.get("skill_name") or "s1")
            return "%s|%s" % (ok, "protected" in msg)
        finally:
            if saved_prot is not None:
                mod.is_protected_builtin = saved_prot

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
