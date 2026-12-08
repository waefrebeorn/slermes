"""twin for agent/tool_guardrails.py:_build_result_reference_stub."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/tool_guardrails.py"
    PY_FN = "_build_result_reference_stub"
    C_FN = "_build_result_reference_stub"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_build_result_reference_stub" in vars(_v):
                if getattr(_v, "__abstractmethods__", None):
                    continue
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._identical_streak_first_call_id = None
        obj._persisted_result_paths = {}
        try:
            r = obj._build_result_reference_stub(fx.get("tool_name") or "t", fx.get("args") or {})
            return str(r)[:60]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
