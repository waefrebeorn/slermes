"""twin for hermes_cli/main.py:_clear_bytecode_cache."""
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
    PY_FN = "_clear_bytecode_cache"
    C_FN = "_clear_bytecode_cache"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import tempfile
        td = Path(tempfile.mkdtemp())
        for rel in (fx.get("dirs") or []):
            (td / rel).mkdir(parents=True, exist_ok=True)
        r = self._fn(td)
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
