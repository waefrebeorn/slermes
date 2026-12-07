"""twin for hermes_cli/model_switch.py:model_input."""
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
    PY_MODULE = "hermes_cli/model_switch.py"
    PY_FN = "model_input"
    C_FN = "model_input"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        req = self._mod.parse_model_switch_args(fx.get("raw") or "m")
        try:
            r = req.model_input
            return str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
