"""twin for tools/registry.py:_module_registers_tools."""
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
    PY_FN = "_module_registers_tools"
    C_FN = "_module_registers_tools"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        fake = types.ModuleType("fake_mod_xyz")
        fake.register = lambda *a, **kw: None
        sys.modules["fake_mod_xyz"] = fake
        try:
            return str(self._fn(fake))
        finally:
            sys.modules.pop("fake_mod_xyz", None)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
