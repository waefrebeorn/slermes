"""twin for agent/auxiliary_client.py:scoped_runtime_main."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "scoped_runtime_main"
    C_FN = "aux__scoped_runtime_main"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._normalize_main_runtime(None)
        with mod.scoped_runtime_main(fx.get("runtime")) as bound:
            inside = mod._runtime_main_value("provider")
        return inside

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
