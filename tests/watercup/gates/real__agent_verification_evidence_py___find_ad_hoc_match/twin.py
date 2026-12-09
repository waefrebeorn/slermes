"""twin for agent/verification_evidence.py:_find_ad_hoc_match."""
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
    PY_FN = "_find_ad_hoc_match"
    C_FN = "_find_ad_hoc_match"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        # Strengthened: "$SCRIPT" in the command materializes
        # under the real tempdir on both sides.
        script = os.path.join(tempfile.gettempdir(), fx.get("script_name") or "hermes-verify-x.py")
        cmd = (fx.get("command") or "").replace("$SCRIPT", script)
        return str(self._fn(cmd, fx.get("root") or ".", fx.get("exit_code") or 0))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
