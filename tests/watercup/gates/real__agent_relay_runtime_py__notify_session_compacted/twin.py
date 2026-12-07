"""twin for agent/relay_runtime.py:notify_session_compacted."""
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
    PY_FN = "notify_session_compacted"
    C_FN = "notify_session_compacted"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "notify_session_compacted" in vars(_v):
                owner_cls = _v
                break
        mod = self._mod
        saved_cfg = getattr(mod, "_segments_config", None)
        obj = object.__new__(owner_cls)
        try:
            if saved_cfg is not None:
                mod._segments_config = lambda: {}
            r = obj.notify_session_compacted(profile_key="prof", session_id="s1")
            return "returned" if r is None else "value"
        finally:
            if saved_cfg is not None:
                mod._segments_config = saved_cfg

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
