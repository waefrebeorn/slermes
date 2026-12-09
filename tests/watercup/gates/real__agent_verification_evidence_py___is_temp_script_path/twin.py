"""twin for agent/verification_evidence.py:_is_temp_script_path."""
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
    PY_MODULE = "agent/verification_evidence.py"
    PY_FN = "_is_temp_script_path"
    C_FN = "_is_temp_script_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        tok = os.path.join(tempfile.gettempdir(), fx.get("name") or "hermes-verify-x.py")
        # Strengthened: the generated twin always passed root=None.
        # Exercise the root-exclusion arm via root kinds.
        rk = fx.get("root")
        if rk == "tempdir":
            root = tempfile.gettempdir()
        elif rk == "parent":
            root = str(Path(tempfile.gettempdir()).parent)
        else:
            root = None
        return str(self._fn(tok, root))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
