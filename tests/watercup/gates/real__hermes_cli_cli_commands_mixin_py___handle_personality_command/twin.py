"""twin for hermes_cli/cli_commands_mixin.py:_handle_personality_command."""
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
    PY_FN = "_handle_personality_command"
    C_FN = "_handle_personality_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_personality_command" in vars(_v):
                owner_cls = _v
                break
        stub = types.ModuleType("hermes_cli.personality")
        stub.describe_personality = lambda name: "desc:" + str(name)
        stub.normalize_personality_name = lambda name: name or "default"
        stub.persist_personality = lambda *a, **kw: None
        stub.prompt_text = lambda name=None: "prompt-text"
        stub.resolve_personality = lambda name=None: types.SimpleNamespace(name=name or "default")
        cfg_stub = types.ModuleType("hermes_cli.config")
        cfg_stub.read_raw_config = lambda: {"display": {"personality": "calm"}}
        saved_pers = sys.modules.get("hermes_cli.personality")
        saved_cfg = sys.modules.get("hermes_cli.config")
        import io as _io, contextlib as _cl
        _buf = _io.StringIO()
        obj = object.__new__(owner_cls)
        obj.personalities = {}
        try:
            sys.modules["hermes_cli.personality"] = stub
            sys.modules["hermes_cli.config"] = cfg_stub
            with _cl.redirect_stdout(_buf):
                obj._handle_personality_command(fx.get("cmd") or "/personality")
            return "printed" if _buf.getvalue().strip() else "silent"
        finally:
            if saved_pers is None:
                sys.modules.pop("hermes_cli.personality", None)
            else:
                sys.modules["hermes_cli.personality"] = saved_pers
            if saved_cfg is None:
                sys.modules.pop("hermes_cli.config", None)
            else:
                sys.modules["hermes_cli.config"] = saved_cfg

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
