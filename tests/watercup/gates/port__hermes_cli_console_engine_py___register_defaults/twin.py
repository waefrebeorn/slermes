"""twin for hermes_cli/console_engine.py:_register_defaults."""
import contextlib
import io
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
    PY_MODULE = "hermes_cli/console_engine.py"
    PY_FN = "_register_defaults"
    C_FN = "_register_defaults"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_register_defaults" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        calls = []
        obj.register = lambda *a, **kw: calls.append(1)
        mod = self._mod
        saved_b = getattr(mod, "_BUILTIN_COMMANDS", None)
        saved_f = getattr(mod, "_CLI_FAMILIES", None)
        try:
            if saved_b is not None:
                mod._BUILTIN_COMMANDS = []
            if saved_f is not None:
                mod._CLI_FAMILIES = {}
            try:
                r = obj._register_defaults()
                return "count:%d" % len(calls)
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            if saved_b is not None:
                mod._BUILTIN_COMMANDS = saved_b
            if saved_f is not None:
                mod._CLI_FAMILIES = saved_f

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
