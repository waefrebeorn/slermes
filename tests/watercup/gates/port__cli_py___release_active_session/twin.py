"""twin for cli.py:_release_active_session."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cli.py"
    PY_FN = "_release_active_session"
    C_FN = "_release_active_session"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_release_active_session" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        calls = []
        lease = types.SimpleNamespace(release=lambda: calls.append(1))
        obj = object.__new__(owner_cls)
        obj._active_session_lease = lease
        obj._release_active_session()
        return "%d|%s" % (len(calls), obj._active_session_lease)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
