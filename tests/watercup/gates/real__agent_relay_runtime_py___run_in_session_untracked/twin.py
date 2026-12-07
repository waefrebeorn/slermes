"""twin for agent/relay_runtime.py:_run_in_session_untracked."""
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
    PY_FN = "_run_in_session_untracked"
    C_FN = "_run_in_session_untracked"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_run_in_session_untracked" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        class _Ctx:
            def run(self, fn):
                return fn()
        obj._session_context = lambda session, allow_closing=False: _Ctx()
        obj.relay = types.SimpleNamespace(get_scope_stack=lambda: None)
        session = types.SimpleNamespace()
        r = obj._run_in_session_untracked(session, lambda x: x + 1, 41)
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
