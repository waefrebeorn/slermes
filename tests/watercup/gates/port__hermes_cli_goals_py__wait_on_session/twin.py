"""twin for hermes_cli/goals.py:wait_on_session."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/goals.py"
    PY_FN = "wait_on_session"
    C_FN = "wait_on_session"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "wait_on_session" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        calls = []
        obj = object.__new__(owner_cls)
        obj._require_active = lambda: None
        obj._park = lambda reason, **kw: calls.append(kw) or "parked-state"
        r = obj.wait_on_session(fx.get("session_id") or "s1")
        return "%s|%s" % (r, calls[0].get("waiting_on_session") if calls else "none")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
