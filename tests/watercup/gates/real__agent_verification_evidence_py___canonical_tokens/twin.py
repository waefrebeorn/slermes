"""twin for agent/verification_evidence.py:_canonical_tokens."""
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
    PY_FN = "_canonical_tokens"
    C_FN = "_canonical_tokens"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        # Strengthened: pass the fixture canonical directly
        # (absent/null -> Python TypeError from shlex.split);
        # canonical_hex carries byte-exact commands.
        if "canonical_hex" in fx:
            return str(self._fn(bytes.fromhex(str(fx.get("canonical_hex"))).decode("utf-8")))
        return str(self._fn(fx.get("canonical")))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
