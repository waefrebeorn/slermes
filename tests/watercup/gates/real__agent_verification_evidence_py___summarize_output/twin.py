"""twin for agent/verification_evidence.py:_summarize_output."""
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
    PY_FN = "_summarize_output"
    C_FN = "_summarize_output"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        # Strengthened: output_repeat materializes long outputs
        # without giant gate.json literals.
        rep = fx.get("output_repeat")
        if isinstance(rep, dict):
            ch = str(rep.get("char") or "a")[:1]
            cnt = int(rep.get("count") or 0)
            out = ch * max(0, cnt)
            if fx.get("pad"):
                out = "  " + out + "  "
            return str(self._fn(out))
        return str(self._fn(fx.get("output") or ""))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
