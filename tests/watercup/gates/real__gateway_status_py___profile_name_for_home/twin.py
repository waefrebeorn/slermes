"""twin for gateway/status.py:_profile_name_for_home."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/status.py"
    PY_FN = "_profile_name_for_home"
    C_FN = "_profile_name_for_home"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        from pathlib import Path as _P
        r = self._fn(_P("/x/" + (fx.get("path") or "")))
        return r if r else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
