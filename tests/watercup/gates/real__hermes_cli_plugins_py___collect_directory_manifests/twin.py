"""twin for hermes_cli/plugins.py:_collect_directory_manifests."""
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
    PY_FN = "_collect_directory_manifests"
    C_FN = "_collect_directory_manifests"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_fn = getattr(mod, "collect_directory_manifests", None)
        owner_cls = None
        for _v in vars(mod).values():
            if isinstance(_v, type) and "_collect_directory_manifests" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        obj.home_path = Path(fx.get("home_path") or "/plugins-home")
        try:
            if saved_fn is not None:
                mod.collect_directory_manifests = lambda home: ["m1", "m2"]
            r = obj._collect_directory_manifests()
            return ",".join(str(x) for x in r)
        finally:
            if saved_fn is not None:
                mod.collect_directory_manifests = saved_fn

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
