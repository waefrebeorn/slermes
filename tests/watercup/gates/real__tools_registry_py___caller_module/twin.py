"""twin for tools/registry.py:_caller_module."""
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
    PY_FN = "_caller_module"
    C_FN = "_caller_module"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_caller_module" in vars(_v):
                owner_cls = _v
                break
        def _helper():
            return owner_cls._caller_module()
        return "mod" if _helper() else "empty"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
