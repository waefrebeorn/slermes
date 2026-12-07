"""twin for hermes_cli/cli_commands_mixin.py:_handle_wake_command."""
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
    PY_FN = "_handle_wake_command"
    C_FN = "_handle_wake_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_wake_command" in vars(_v):
                owner_cls = _v
                break
        mod = self._mod
        calls = []
        saved_cp = getattr(mod, "_cp", None)
        import io as _io, contextlib as _cl
        _buf = _io.StringIO()
        obj = object.__new__(owner_cls)
        obj._wake_word_active = False
        obj._start_wake_word_listener = lambda announce=False: calls.append("start") or True
        obj._stop_wake_word_listener = lambda announce=False: calls.append("stop")
        obj._persist_wake_word_enabled = lambda enabled: calls.append("persist")
        try:
            if saved_cp is not None:
                mod._cp = lambda *a, **kw: calls.append(a)
            with _cl.redirect_stdout(_buf):
                obj._handle_wake_command(fx.get("command") or "/wake bogus")
            return "printed" if (calls or _buf.getvalue().strip()) else "silent"
        finally:
            if saved_cp is not None:
                mod._cp = saved_cp

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
