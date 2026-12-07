"""twin for hermes_cli/cli_commands_mixin.py:_persist_wake_word_enabled."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_commands_mixin.py"
    PY_FN = "_persist_wake_word_enabled"
    C_FN = "_persist_wake_word_enabled"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_persist_wake_word_enabled" in vars(_v):
                owner_cls = _v
                break
        mod = self._mod
        saved_probe = getattr(mod, "_probe", None)
        saved_save = getattr(mod, "_save", None)
        saved_dim = getattr(mod, "_dim", None)
        saved_cp = getattr(mod, "_cp", None)
        calls = []
        obj = object.__new__(owner_cls)
        try:
            if saved_probe is not None:
                mod._probe = lambda *a, **kw: {"enabled": False}
            if saved_save is not None:
                mod._save = lambda *a, **kw: calls.append(a) or True
            if saved_dim is not None:
                mod._dim = lambda s: s
            if saved_cp is not None:
                mod._cp = lambda *a, **kw: calls.append("cp")
            obj._persist_wake_word_enabled(bool(fx.get("enabled", True)))
            return "saved" if calls else "silent"
        finally:
            if saved_probe is not None:
                mod._probe = saved_probe
            if saved_save is not None:
                mod._save = saved_save
            if saved_dim is not None:
                mod._dim = saved_dim
            if saved_cp is not None:
                mod._cp = saved_cp

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
