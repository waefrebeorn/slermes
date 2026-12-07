"""twin for hermes_cli/auth.py:__delattr__."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth.py"
    PY_FN = "__delattr__"
    C_FN = "__delattr__"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import hermes_cli.auth_constants as _ac
        owner_cls = None
        for _v in vars(_ac).values():
            if isinstance(_v, type) and "__delattr__" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        fake = types.ModuleType("fakehttpx")
        fake.x = 1
        obj = object.__new__(owner_cls)
        object.__setattr__(obj, "_mod", fake)
        try:
            obj.__delattr__(fx.get("name") or "x")
        except AttributeError:
            pass
        return "deleted" if not hasattr(fake, "x") else "kept"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
