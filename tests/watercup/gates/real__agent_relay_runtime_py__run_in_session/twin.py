"""twin for agent/relay_runtime.py:run_in_session."""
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
    PY_FN = "run_in_session"
    C_FN = "run_in_session"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "run_in_session" in vars(_v):
                _f = vars(_v)["run_in_session"]
                if getattr(_f, "__code__", None) is not None and _f.__code__.co_firstlineno == 617:
                    owner_cls = _v
                    break
        import contextlib as _cl
        obj = object.__new__(owner_cls)
        obj._operation = lambda: _cl.nullcontext()
        obj._run_in_session_untracked = lambda session, cb, *a, **kw: "sentinel"
        r = obj.run_in_session(types.SimpleNamespace(), lambda: None)
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
