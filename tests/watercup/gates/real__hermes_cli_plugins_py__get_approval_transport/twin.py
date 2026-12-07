"""twin for hermes_cli/plugins.py:get_approval_transport."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins.py"
    PY_FN = "get_approval_transport"
    C_FN = "get_approval_transport"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "get_approval_transport" in vars(_v):
                owner_cls = _v
                break
        mod = self._mod
        saved_home = getattr(mod, "get_hermes_home", None)
        obj = object.__new__(owner_cls)
        transport = types.SimpleNamespace(profile_home=str(Path(fx.get("profile_home") or "/home/u/.hermes").resolve()))
        obj._approval_transports = {"appr": transport}
        try:
            if saved_home is not None:
                mod.get_hermes_home = lambda: Path(fx.get("home") or "/home/u/.hermes")
            r = obj.get_approval_transport(fx.get("name") or "appr")
            return "found" if r is transport else "None"
        finally:
            if saved_home is not None:
                mod.get_hermes_home = saved_home

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
