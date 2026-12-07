"""twin for gateway/status.py:_canonical_hermes_home."""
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
    PY_FN = "_canonical_hermes_home"
    C_FN = "_canonical_hermes_home"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile, os as _os
        td = Path(tempfile.mkdtemp())
        saved_cwd = _os.getcwd()
        try:
            _os.chdir(td)
            r = self._fn(fx.get("path") or "")
            s = str(r).replace("\\", "/")
            import re as _re
            s = _re.sub(r"^[a-z]:", "", s)
            td_s = str(td).replace("\\", "/")
            td_s = _re.sub(r"^[a-z]:", "", td_s)
            return s.replace(td_s, "@BASE@")
        finally:
            _os.chdir(saved_cwd)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
