"""twin for hermes_cli/cli_commands_mixin.py:_handle_kanban_command."""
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
    PY_FN = "_handle_kanban_command"
    C_FN = "_handle_kanban_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_kanban_command" in vars(_v):
                owner_cls = _v
                break
        stub = types.ModuleType("hermes_cli.kanban")
        calls = []
        def _run_slash(rest):
            calls.append(rest)
            return "kanban-out"
        stub.run_slash = _run_slash
        saved_kb = sys.modules.get("hermes_cli.kanban")
        import io as _io, contextlib as _cl
        _buf = _io.StringIO()
        obj = object.__new__(owner_cls)
        try:
            sys.modules["hermes_cli.kanban"] = stub
            with _cl.redirect_stdout(_buf):
                obj._handle_kanban_command(fx.get("cmd") or "/kanban list")
            return "%s|%s" % (calls[0] if calls else "none", "out" if "kanban-out" in _buf.getvalue() else "noout")
        finally:
            if saved_kb is None:
                sys.modules.pop("hermes_cli.kanban", None)
            else:
                sys.modules["hermes_cli.kanban"] = saved_kb

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
