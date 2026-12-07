"""twin for hermes_cli/cli_commands_mixin.py:_handle_skin_command."""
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
    PY_FN = "_handle_skin_command"
    C_FN = "_handle_skin_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_skin_command" in vars(_v):
                owner_cls = _v
                break
        cli_stub = types.ModuleType("cli")
        cli_stub._ACCENT = ""
        skin_stub = types.ModuleType("hermes_cli.skin_engine")
        skin_stub.list_skins = lambda: [{"name": "default", "description": "d", "source": "builtin"}]
        skin_stub.set_active_skin = lambda name: None
        skin_stub.get_active_skin_name = lambda: "default"
        saved_cli = sys.modules.get("cli")
        saved_skin = sys.modules.get("hermes_cli.skin_engine")
        mod = self._mod
        calls = []
        saved_pr = getattr(mod, "_pr", None)
        obj = object.__new__(owner_cls)
        try:
            sys.modules["cli"] = cli_stub
            sys.modules["hermes_cli.skin_engine"] = skin_stub
            if saved_pr is not None:
                mod._pr = lambda *a, **kw: calls.append(a)
            obj._handle_skin_command(fx.get("cmd") or "/skin")
            return "printed" if calls else "silent"
        finally:
            if saved_cli is None:
                sys.modules.pop("cli", None)
            else:
                sys.modules["cli"] = saved_cli
            if saved_skin is None:
                sys.modules.pop("hermes_cli.skin_engine", None)
            else:
                sys.modules["hermes_cli.skin_engine"] = saved_skin
            if saved_pr is not None:
                mod._pr = saved_pr

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
