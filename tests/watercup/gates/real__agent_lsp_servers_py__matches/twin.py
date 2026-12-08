"""twin for agent/lsp/servers.py:matches."""
import importlib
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
    PY_MODULE = "agent/lsp/servers.py"
    PY_FN = "matches"
    C_FN = "matches"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("ServerDef")
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj.extensions = (fx.get("ext") or ".py",)
        return str(obj.matches(fx.get("path") or "x.py"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
