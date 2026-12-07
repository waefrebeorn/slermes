"""twin for hermes_cli/auth.py:__setattr__."""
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
    PY_FN = "__setattr__"
    C_FN = "__setattr__"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import hermes_cli.auth_constants as _ac
        owner_cls = None
        for _v in vars(_ac).values():
            if isinstance(_v, type) and "__setattr__" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        fake = types.ModuleType("fakehttpx")
        obj = object.__new__(owner_cls)
        object.__setattr__(obj, "_mod", fake)
        obj.__setattr__(fx.get("name") or "x", 5)
        return "set:%s" % getattr(fake, "x", "missing")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
