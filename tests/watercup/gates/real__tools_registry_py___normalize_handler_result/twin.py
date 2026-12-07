"""twin for tools/registry.py:_normalize_handler_result."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/registry.py"
    PY_FN = "_normalize_handler_result"
    C_FN = "_normalize_handler_result"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_normalize_handler_result" in vars(_v):
                owner_cls = _v
                break
        r = owner_cls._normalize_handler_result("toolx", fx.get("result") if "result" in fx else 123)
        return "int" if "int" in str(r) else "other"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
