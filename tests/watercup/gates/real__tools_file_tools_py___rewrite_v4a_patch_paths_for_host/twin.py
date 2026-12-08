"""twin for tools/file_tools.py:_rewrite_v4a_patch_paths_for_host."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/file_tools.py"
    PY_FN = "_rewrite_v4a_patch_paths_for_host"
    C_FN = "_rewrite_v4a_patch_paths_for_host"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        patch = fx.get("patch") or "*** Update File: a.py\n-x"
        r = self._fn(patch, {"a.py": "C:/host/a.py"}, {}, types.SimpleNamespace(env=None))
        return str(r).splitlines()[0] if str(r) else ""


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
