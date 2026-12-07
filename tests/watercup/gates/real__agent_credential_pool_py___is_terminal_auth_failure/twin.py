"""twin for agent/credential_pool.py:_is_terminal_auth_failure."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/credential_pool.py"
    PY_FN = "_is_terminal_auth_failure"
    C_FN = "_is_terminal_auth_failure"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        owner_cls = None
        for _v in vars(mod).values():
            if isinstance(_v, type) and "_is_terminal_auth_failure" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        return str(obj._is_terminal_auth_failure(fx.get("status_code"), fx.get("normalized_error") or {}))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
