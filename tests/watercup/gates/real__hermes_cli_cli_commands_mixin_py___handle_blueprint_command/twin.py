"""twin for hermes_cli/cli_commands_mixin.py:_handle_blueprint_command."""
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
    PY_FN = "_handle_blueprint_command"
    C_FN = "_handle_blueprint_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_blueprint_command" in vars(_v):
                owner_cls = _v
                break
        stub = types.ModuleType("hermes_cli.blueprint_cmd")
        calls = []
        def _handler(args):
            calls.append(args)
            return types.SimpleNamespace(text="catalog text", agent_seed=None)
        stub.handle_blueprint_command = _handler
        saved_bc = sys.modules.get("hermes_cli.blueprint_cmd")
        printed = []
        obj = object.__new__(owner_cls)
        obj._console_print = lambda *a, **kw: printed.append(a)
        try:
            sys.modules["hermes_cli.blueprint_cmd"] = stub
            obj._handle_blueprint_command(fx.get("cmd") or "/blueprint")
            return "printed" if printed and "catalog text" in str(printed[0]) else "other"
        finally:
            if saved_bc is None:
                sys.modules.pop("hermes_cli.blueprint_cmd", None)
            else:
                sys.modules["hermes_cli.blueprint_cmd"] = saved_bc

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
