"""twin for agent/relay_runtime.py:_consume_deferred_close."""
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
    PY_FN = "_consume_deferred_close"
    C_FN = "_consume_deferred_close"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_consume_deferred_close" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        lease = types.SimpleNamespace(live_runtime=lambda: None)
        r = obj._consume_deferred_close(lease)
        return "returned" if r is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
