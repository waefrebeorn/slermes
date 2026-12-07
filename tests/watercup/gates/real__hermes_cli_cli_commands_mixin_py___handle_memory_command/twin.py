"""twin for hermes_cli/cli_commands_mixin.py:_handle_memory_command."""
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
    PY_FN = "_handle_memory_command"
    C_FN = "_handle_memory_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_memory_command" in vars(_v):
                owner_cls = _v
                break
        stub = types.ModuleType("hermes_cli.write_approval_commands")
        calls = []
        stub.handle_pending_subcommand = lambda *a, **kw: calls.append(a) or "handled"
        wa_stub = types.ModuleType("tools.write_approval")
        wa_stub.MEMORY = "memory"
        wa_stub.USER = "user"
        saved_wac = sys.modules.get("hermes_cli.write_approval_commands")
        saved_wa = sys.modules.get("tools.write_approval")
        saved_pkg = sys.modules.get("tools")
        obj = object.__new__(owner_cls)
        obj.agent = None
        try:
            sys.modules["hermes_cli.write_approval_commands"] = stub
            _pkg = types.ModuleType("tools")
            _pkg.write_approval = wa_stub
            _pkg.__path__ = []
            sys.modules["tools"] = _pkg
            sys.modules["tools.write_approval"] = wa_stub
            mt_stub = types.ModuleType("tools.memory_tool")
            class _MS:
                def __init__(self, *a, **kw):
                    pass
                def __getattr__(self, name):
                    return lambda *a, **kw: None
            mt_stub.MemoryStore = _MS
            mt_stub.load_on_disk_store = lambda *a, **kw: _MS()
            sys.modules["tools.memory_tool"] = mt_stub
            r = obj._handle_memory_command(fx.get("cmd") or "/memory pending")
            return "handled" if calls else "silent"
        finally:
            if saved_wac is None:
                sys.modules.pop("hermes_cli.write_approval_commands", None)
            else:
                sys.modules["hermes_cli.write_approval_commands"] = saved_wac
            if saved_wa is None:
                sys.modules.pop("tools.write_approval", None)
            else:
                sys.modules["tools.write_approval"] = saved_wa
            if saved_pkg is None:
                sys.modules.pop("tools", None)
            else:
                sys.modules["tools"] = saved_pkg

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
