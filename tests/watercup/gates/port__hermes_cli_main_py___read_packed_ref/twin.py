"""twin for hermes_cli/main.py:_read_packed_ref."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main.py"
    PY_FN = "_read_packed_ref"
    C_FN = "_read_packed_ref"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import tempfile
        td = Path(tempfile.mkdtemp())
        if fx.get("packed_refs") is not None:
            (td / "packed-refs").write_text(fx.get("packed_refs") or "")
        r = self._fn(td, fx.get("ref") or "")
        return r if r else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
