"""twin for gateway/pairing.py:_user_id_aliases."""
import contextlib
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/pairing.py"
    PY_FN = "_user_id_aliases"
    C_FN = "_user_id_aliases"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("platform") or "telegram", fx.get("user_id") or " u1 ")
        return ",".join(sorted(r)) if isinstance(r, (set, frozenset, list)) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
