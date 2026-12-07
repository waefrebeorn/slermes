"""twin for tools/skill_usage.py:archive_skill."""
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
    PY_FN = "archive_skill"
    C_FN = "archive_skill"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        saved_find = getattr(mod, "_find_skill_dir", None)
        saved_ext = getattr(mod, "_find_external_skill_dir", None)
        try:
            if saved_find is not None:
                mod._find_skill_dir = lambda name: None
            if saved_ext is not None:
                mod._find_external_skill_dir = lambda name: td
            ok, msg = self._fn(fx.get("skill_name") or "s1")
            return "%s|%s" % (ok, "read-only" in msg)
        finally:
            if saved_find is not None:
                mod._find_skill_dir = saved_find
            if saved_ext is not None:
                mod._find_external_skill_dir = saved_ext

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
