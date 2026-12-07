"""twin for hermes_cli/plugins.py:_scan_directory."""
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
    PY_FN = "_scan_directory"
    C_FN = "_scan_directory"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_fn = getattr(mod, "scan_directory", None)
        owner_cls = None
        for _v in vars(mod).values():
            if isinstance(_v, type) and "_scan_directory" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        try:
            if saved_fn is not None:
                mod.scan_directory = lambda path, source, skip_names=None: ["s1"]
            r = obj._scan_directory(Path(fx.get("path") or "/plugdir"), fx.get("source") or "user")
            return ",".join(str(x) for x in r)
        finally:
            if saved_fn is not None:
                mod.scan_directory = saved_fn

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
