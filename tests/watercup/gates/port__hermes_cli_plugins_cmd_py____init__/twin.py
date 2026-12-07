"""twin for hermes_cli/plugins_cmd.py:__init__."""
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
    PY_MODULE = "hermes_cli/plugins_cmd.py"
    PY_FN = "__init__"
    C_FN = "__init__"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod).get("PluginOperationError")
        if cls is None:
            return "noclass"
        obj = cls(fx.get("message") or "boom", failure_class=fx.get("failure_class") or "clone_failed")
        return str(getattr(obj, "failure_class", "?"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
