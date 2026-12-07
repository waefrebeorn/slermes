"""twin for hermes_cli/cli_commands_mixin.py:_handle_bundles_command."""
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
    PY_FN = "_handle_bundles_command"
    C_FN = "_handle_bundles_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_bundles_command" in vars(_v):
                owner_cls = _v
                break
        mod = self._mod
        cli_stub = types.ModuleType("cli")
        cli_stub.ChatConsole = object
        cli_stub._BOLD = ""
        cli_stub._RST = ""
        cli_stub._accent_hex = "#fff"
        cli_stub._DIM = ""
        se_stub = types.ModuleType("hermes_cli.slash_exec")
        se_stub.CommandContext = lambda surface=None: types.SimpleNamespace(surface=surface)
        se_stub.execute_command = lambda name, ctx: types.SimpleNamespace(data={"bundles": [], "dir": "/bundles"})
        saved_cli = sys.modules.get("cli")
        saved_se = sys.modules.get("hermes_cli.slash_exec")
        calls = []
        saved_cp = getattr(mod, "_cp", None)
        obj = object.__new__(owner_cls)
        try:
            sys.modules["cli"] = cli_stub
            sys.modules["hermes_cli.slash_exec"] = se_stub
            if saved_cp is not None:
                mod._cp = lambda *a, **kw: calls.append(a)
            obj._handle_bundles_command(fx.get("cmd") or "/bundles")
            return "printed" if calls else "silent"
        finally:
            if saved_cli is None:
                sys.modules.pop("cli", None)
            else:
                sys.modules["cli"] = saved_cli
            if saved_se is None:
                sys.modules.pop("hermes_cli.slash_exec", None)
            else:
                sys.modules["hermes_cli.slash_exec"] = saved_se
            if saved_cp is not None:
                mod._cp = saved_cp

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
