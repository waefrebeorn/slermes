"""twin for gateway/pairing.py:_default_pairing_dir."""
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
    PY_FN = "_default_pairing_dir"
    C_FN = "_default_pairing_dir"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "PAIRING_DIR", None)
        try:
            mod.PAIRING_DIR = Path(tempfile.mkdtemp()) / "pairing"
            return str(Path(self._fn()).name)
        finally:
            mod.PAIRING_DIR = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
