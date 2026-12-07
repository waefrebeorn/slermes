"""twin for hermes_cli/plugins.py:_scan_entry_points."""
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
    PY_FN = "_scan_entry_points"
    C_FN = "_scan_entry_points"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_fn = getattr(mod, "discover_entrypoint_manifests", None)
        owner_cls = None
        for _v in vars(mod).values():
            if isinstance(_v, type) and "_scan_entry_points" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        try:
            if saved_fn is not None:
                mod.discover_entrypoint_manifests = lambda: ["e1"]
            r = obj._scan_entry_points()
            return ",".join(str(x) for x in r)
        finally:
            if saved_fn is not None:
                mod.discover_entrypoint_manifests = saved_fn

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
