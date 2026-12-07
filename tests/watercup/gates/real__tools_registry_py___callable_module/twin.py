"""twin for tools/registry.py:_callable_module."""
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
    PY_FN = "_callable_module"
    C_FN = "_callable_module"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_callable_module" in vars(_v):
                owner_cls = _v
                break
        def _plain():
            pass
        def _helper():
            return owner_cls._callable_module(_plain)
        return "mod" if _helper() else "empty"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
