"""twin for hermes_cli/cli_commands_mixin.py:_handle_init_command."""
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
    PY_FN = "_handle_init_command"
    C_FN = "_handle_init_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_init_command" in vars(_v):
                owner_cls = _v
                break
        stub = types.ModuleType("hermes_cli.init_command")
        stub.build_init_prompt_for_cwd = lambda extra="", session_key="": "PROMPT-TEXT"
        saved_ic = sys.modules.get("hermes_cli.init_command")
        calls = []
        obj = object.__new__(owner_cls)
        obj._queue_prompt_turn = lambda *a, **kw: calls.append(a)
        try:
            sys.modules["hermes_cli.init_command"] = stub
            obj._handle_init_command(fx.get("cmd") or "/init")
            return str(calls[0][0]) if calls else "none"
        finally:
            if saved_ic is None:
                sys.modules.pop("hermes_cli.init_command", None)
            else:
                sys.modules["hermes_cli.init_command"] = saved_ic

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
