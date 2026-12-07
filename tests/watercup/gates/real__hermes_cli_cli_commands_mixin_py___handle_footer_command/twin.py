"""twin for hermes_cli/cli_commands_mixin.py:_handle_footer_command."""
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
    PY_FN = "_handle_footer_command"
    C_FN = "_handle_footer_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_footer_command" in vars(_v):
                owner_cls = _v
                break
        mod = self._mod
        stub = types.ModuleType("hermes_cli.config")
        stub.load_config = lambda: fx.get("config") or {}
        saved_cfg = sys.modules.get("hermes_cli.config")
        calls = []
        obj = object.__new__(owner_cls)
        obj._toggle_setting = lambda *a, **kw: calls.append((a, kw.get("config_key")))
        try:
            sys.modules["hermes_cli.config"] = stub
            obj._handle_footer_command(fx.get("cmd_original") or "/footer")
            return str(calls[0][1]) if calls else "none"
        finally:
            if saved_cfg is None:
                sys.modules.pop("hermes_cli.config", None)
            else:
                sys.modules["hermes_cli.config"] = saved_cfg

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
