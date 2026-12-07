"""twin for agent/models_dev.py:format_capabilities."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/models_dev.py"
    PY_FN = "format_capabilities"
    C_FN = "format_capabilities"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "format_capabilities" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj.reasoning = True
        obj.tool_call = False
        obj.structured_output = False
        obj.open_weights = False
        if hasattr(obj, "supports_vision"):
            pass
        try:
            obj.supports_vision = lambda: False
        except Exception:
            pass
        try:
            obj.supports_pdf = lambda: False
        except Exception:
            pass
        try:
            obj.supports_audio_input = lambda: False
        except Exception:
            pass
        return str(obj.format_capabilities())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
