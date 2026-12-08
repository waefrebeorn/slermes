"""twin for hermes_cli/web_deps.py:__enter__."""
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
    PY_FN = "__enter__"
    C_FN = "__enter__"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        seen = []
        class _CM:
            def __enter__(self):
                seen.append("enter")
                return "entered"
            def __exit__(self, *exc):
                seen.append("exit")
                return False
        stub = types.ModuleType("ve_stub_mod")
        stub.STATE = _CM()
        sys.modules["ve_stub_mod"] = stub
        cls = vars(self._mod).get("LateState")
        if cls is None:
            return "noclass"
        proxy = cls("STATE", module="ve_stub_mod")
        with proxy as v:
            pass
        return "%s:%s" % (v, seen)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
