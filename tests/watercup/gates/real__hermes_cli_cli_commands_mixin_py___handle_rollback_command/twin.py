"""twin for hermes_cli/cli_commands_mixin.py:_handle_rollback_command."""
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
    PY_FN = "_handle_rollback_command"
    C_FN = "_handle_rollback_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_rollback_command" in vars(_v):
                owner_cls = _v
                break
        _stub = types.ModuleType("hermes_cli.gateway_side")
        _stub.connection_for = lambda cli: None
        _saved = sys.modules.get("hermes_cli.gateway_side")
        sys.modules["hermes_cli.gateway_side"] = _stub
        _stub = types.ModuleType("hermes_cli.gateway_rollback")
        _stub.rollback = lambda *a, **kw: None
        _saved = sys.modules.get("hermes_cli.gateway_rollback")
        sys.modules["hermes_cli.gateway_rollback"] = _stub
        mgr_stub = types.ModuleType("agent.checkpoints.manager")
        mgr_stub.format_checkpoint_list = lambda *a, **kw: "list"
        saved_mgr = sys.modules.get("agent.checkpoints.manager")
        sys.modules["agent.checkpoints.manager"] = mgr_stub
        obj = object.__new__(owner_cls)
        obj._checkpoint_manager = lambda lines: None
        try:
            r = obj._handle_rollback_command(fx.get("command") or "/rollback")
            return "returned" if r is None else "value"
        finally:
            if saved_mgr is None:
                sys.modules.pop("agent.checkpoints.manager", None)
            else:
                sys.modules["agent.checkpoints.manager"] = saved_mgr

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
