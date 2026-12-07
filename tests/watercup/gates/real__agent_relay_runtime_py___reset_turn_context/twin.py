"""twin for agent/relay_runtime.py:_reset_turn_context."""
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
    PY_FN = "_reset_turn_context"
    C_FN = "_reset_turn_context"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_reset_turn_context" in vars(_v):
                owner_cls = _v
                break
        mod = self._mod
        fake = types.SimpleNamespace(closed=False, _previous_turn=None)
        token = mod._CURRENT_TURN.set(fake)
        try:
            owner_cls._reset_turn_context(fake)
            return "None" if mod._CURRENT_TURN.get() is None else "kept"
        finally:
            mod._CURRENT_TURN.reset(token)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
