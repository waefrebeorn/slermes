"""twin for agent/relay_runtime.py:release_conversation."""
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
    PY_FN = "release_conversation"
    C_FN = "release_conversation"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "release_conversation" in vars(_v):
                _f = vars(_v)["release_conversation"]
                if getattr(_f, "__code__", None) is not None:
                    owner_cls = _v
                    break
        lease = types.SimpleNamespace(released=False)
        r = self._mod.SESSION_COORDINATOR.release_conversation(lease)
        return str(lease.released)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
