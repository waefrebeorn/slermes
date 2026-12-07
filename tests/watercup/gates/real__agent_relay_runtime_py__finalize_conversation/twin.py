"""twin for agent/relay_runtime.py:finalize_conversation."""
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
    PY_FN = "finalize_conversation"
    C_FN = "finalize_conversation"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "finalize_conversation" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        obj.registry = types.SimpleNamespace(for_profile=lambda key, create=True: None)
        r = obj.finalize_conversation(profile_key="prof", session_id="sess")
        return "returned" if r is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
