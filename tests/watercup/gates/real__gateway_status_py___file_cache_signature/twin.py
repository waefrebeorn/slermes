"""twin for gateway/status.py:_file_cache_signature."""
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
    PY_FN = "_file_cache_signature"
    C_FN = "_file_cache_signature"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import tempfile
        td = Path(tempfile.mkdtemp())
        p = td / "f.bin"
        if fx.get("exists"):
            p.write_text(fx.get("content") or "")
        r = self._fn(p)
        if not r[0]:
            return "False|none|none"
        return "True|%s" % r[2]

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
