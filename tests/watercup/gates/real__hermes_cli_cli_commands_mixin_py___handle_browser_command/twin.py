"""twin for hermes_cli/cli_commands_mixin.py:_handle_browser_command."""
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
    PY_FN = "_handle_browser_command"
    C_FN = "_handle_browser_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_browser_command" in vars(_v):
                owner_cls = _v
                break
        mod = self._mod
        calls = []
        saved_subs = getattr(mod, "_BROWSER_SUBCOMMANDS", None)
        obj = object.__new__(owner_cls)
        try:
            if saved_subs is not None:
                mod._BROWSER_SUBCOMMANDS = {"status": lambda *a, **kw: calls.append(a)}
            obj._handle_browser_command(fx.get("cmd") or "/browser status")
            return "handled" if calls else "silent"
        finally:
            if saved_subs is not None:
                mod._BROWSER_SUBCOMMANDS = saved_subs

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
