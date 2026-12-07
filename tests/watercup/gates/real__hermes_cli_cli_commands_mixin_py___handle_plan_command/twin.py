"""twin for hermes_cli/cli_commands_mixin.py:_handle_plan_command."""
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
    PY_FN = "_handle_plan_command"
    C_FN = "_handle_plan_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_plan_command" in vars(_v):
                owner_cls = _v
                break
        _stub = types.ModuleType("agent.plan_prompt")
        _stub.build_plan_prompt = lambda task: "PLAN-PROMPT"
        _saved = sys.modules.get("agent.plan_prompt")
        sys.modules["agent.plan_prompt"] = _stub
        calls = []
        obj = object.__new__(owner_cls)
        obj._queue_prompt_turn = lambda *a, **kw: calls.append(a)
        try:
            obj._handle_plan_command(fx.get("cmd") or "/plan do it")
            return str(calls[0][0]) if calls else "none"
        finally:
            pass


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
