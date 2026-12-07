"""twin for tools/skill_usage.py:list_archived_skill_names."""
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
    PY_FN = "list_archived_skill_names"
    C_FN = "list_archived_skill_names"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp()) / "missing"
        saved_ad = getattr(mod, "_archive_dir", None)
        try:
            if saved_ad is not None:
                mod._archive_dir = lambda: td
            return "count:%d" % len(self._fn())
        finally:
            if saved_ad is not None:
                mod._archive_dir = saved_ad

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
