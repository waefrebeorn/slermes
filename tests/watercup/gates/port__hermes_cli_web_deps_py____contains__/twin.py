"""twin for hermes_cli/web_deps.py:__contains__."""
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
    PY_MODULE = "hermes_cli/web_deps.py"
    PY_FN = "__contains__"
    C_FN = "__contains__"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("ve_stub_mod")
        stub.STATE = {"a": 1}
        sys.modules["ve_stub_mod"] = stub
        cls = vars(self._mod).get("LateState")
        if cls is None:
            return "noclass"
        proxy = cls("STATE", module="ve_stub_mod")
        return str("a" in proxy)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
