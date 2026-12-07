"""twin for agent/relay_runtime.py:_load_nemo_relay."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/relay_runtime.py"
    PY_FN = "_load_nemo_relay"
    C_FN = "_load_nemo_relay"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("nemo_relay")
        saved_nr = sys.modules.get("nemo_relay")
        try:
            sys.modules["nemo_relay"] = stub
            r = self._fn()
            return "same" if r is stub else "other"
        finally:
            if saved_nr is None:
                sys.modules.pop("nemo_relay", None)
            else:
                sys.modules["nemo_relay"] = saved_nr

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
