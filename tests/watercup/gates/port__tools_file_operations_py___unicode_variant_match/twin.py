"""twin for tools/file_operations.py:_unicode_variant_match."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/file_operations.py"
    PY_FN = "_unicode_variant_match"
    C_FN = "_unicode_variant_match"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_unicode_variant_match" in vars(_v):
                if getattr(_v, "__abstractmethods__", None):
                    continue
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._exec = lambda cmd: types.SimpleNamespace(stdout="", stderr="", returncode=0)
        try:
            r = obj._unicode_variant_match(fx.get("path") or "nope.txt")
            return "None" if r is None else str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
