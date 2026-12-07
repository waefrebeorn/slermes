"""twin for hermes_cli/cli_commands_mixin.py:_handle_skills_command."""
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
    PY_FN = "_handle_skills_command"
    C_FN = "_handle_skills_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_skills_command" in vars(_v):
                owner_cls = _v
                break
        _stub = types.ModuleType("cli")
        _stub.ChatConsole = object
        _stub._DIM = ''
        _stub._BOLD = ''
        _stub._RST = ''
        _stub._accent_hex = '#fff'
        _stub._ACCENT = ""
        _saved = sys.modules.get("cli")
        sys.modules["cli"] = _stub
        _stub = types.ModuleType("hermes_cli.write_approval_commands")
        _stub.handle_pending_subcommand = lambda *a, **kw: 'handled'
        _saved = sys.modules.get("hermes_cli.write_approval_commands")
        sys.modules["hermes_cli.write_approval_commands"] = _stub
        _stub = types.ModuleType("tools.write_approval")
        _stub.SKILLS = 'skills'
        _saved = sys.modules.get("tools.write_approval")
        sys.modules["tools.write_approval"] = _stub
        _stub = types.ModuleType("hermes_cli.skills_hub")
        _stub.run_skills_hub = lambda *a, **kw: 'hub-out'
        _stub.handle_skills_command = lambda *a, **kw: 'hub-out'
        _stub.skills_command = lambda *a, **kw: 'hub-out'
        _hub_calls = []
        _stub.handle_skills_slash = lambda *a, **kw: _hub_calls.append(a) or 'hub-out'
        _saved = sys.modules.get("hermes_cli.skills_hub")
        sys.modules["hermes_cli.skills_hub"] = _stub
        import io as _io, contextlib as _cl
        _buf = _io.StringIO()
        mod = self._mod
        calls = []
        saved_cp = getattr(mod, "_cp", None)
        obj = object.__new__(owner_cls)
        try:
            if saved_cp is not None:
                mod._cp = lambda *a, **kw: calls.append(a)
            with _cl.redirect_stdout(_buf):
                obj._handle_skills_command(fx.get("cmd") or "/skills")
            return "printed" if _hub_calls else "silent"
        finally:
            if saved_cp is not None:
                mod._cp = saved_cp

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
