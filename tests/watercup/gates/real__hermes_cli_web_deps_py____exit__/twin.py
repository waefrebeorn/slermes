"""twin for hermes_cli/web_deps.py:__exit__."""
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
    PY_FN = "__exit__"
    C_FN = "__exit__"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        seen = []
        class _CM:
            def __enter__(self):
                return "entered"
            def __exit__(self, exc_type, exc, tb):
                seen.append(exc_type.__name__ if exc_type else "none")
                return True
        stub = types.ModuleType("ve_stub_mod")
        stub.STATE = _CM()
        sys.modules["ve_stub_mod"] = stub
        cls = vars(self._mod).get("LateState")
        if cls is None:
            return "noclass"
        proxy = cls("STATE", module="ve_stub_mod")
        try:
            with proxy:
                raise ValueError("boom")
        except ValueError:
            seen.append("propagated")
        return "%s" % (seen,)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
