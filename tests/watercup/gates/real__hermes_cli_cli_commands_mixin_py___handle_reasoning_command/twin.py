"""twin for hermes_cli/cli_commands_mixin.py:_handle_reasoning_command."""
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
    PY_FN = "_handle_reasoning_command"
    C_FN = "_handle_reasoning_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_reasoning_command" in vars(_v):
                owner_cls = _v
                break
        _stub = types.ModuleType("cli")
        _stub.CLI_CONFIG = {}
        _stub._parse_reasoning_config = lambda cfg: {}
        _stub.save_config_value = lambda *a, **kw: None
        _stub._DIM = ""
        _stub._BOLD = ""
        _stub._RST = ""
        _stub._accent_hex = "#fff"
        _stub._ACCENT = ""
        _stub.ChatConsole = object
        _saved = sys.modules.get("cli")
        sys.modules["cli"] = _stub
        _stub = types.ModuleType("agent.reasoning_effort")
        _stub.effort_display_label = lambda v: str(v)
        _saved = sys.modules.get("agent.reasoning_effort")
        sys.modules["agent.reasoning_effort"] = _stub
        _stub = types.ModuleType("hermes_cli.codex_runtime_switch")
        _stub.get_current_runtime = lambda cfg=None: 'chat'
        _saved = sys.modules.get("hermes_cli.codex_runtime_switch")
        sys.modules["hermes_cli.codex_runtime_switch"] = _stub
        mod = self._mod
        calls = []
        saved_cp = getattr(mod, "_cp", None)
        import io as _io, contextlib as _cl
        _buf = _io.StringIO()
        obj = object.__new__(owner_cls)
        obj.agent = None
        obj.provider = None
        obj.model = None
        try:
            if saved_cp is not None:
                mod._cp = lambda *a, **kw: calls.append(a)
            with _cl.redirect_stdout(_buf):
                obj._handle_reasoning_command(fx.get("cmd") or "/reasoning show")
            return "printed" if (calls or _buf.getvalue().strip()) else "silent"
        finally:
            if saved_cp is not None:
                mod._cp = saved_cp

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
