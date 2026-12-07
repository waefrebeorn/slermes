"""twin for hermes_cli/cli_commands_mixin.py:_handle_learn_command."""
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
    PY_FN = "_handle_learn_command"
    C_FN = "_handle_learn_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_learn_command" in vars(_v):
                owner_cls = _v
                break
        stub = types.ModuleType("agent.learn_prompt")
        stub.build_learn_prompt = lambda req: "PROMPT:" + str(req)
        saved_lp = sys.modules.get("agent.learn_prompt")
        calls = []
        obj = object.__new__(owner_cls)
        obj._queue_prompt_turn = lambda *a, **kw: calls.append(a)
        try:
            sys.modules["agent.learn_prompt"] = stub
            obj._handle_learn_command(fx.get("cmd") or "/learn make a skill")
            return str(calls[0][0]) if calls else "none"
        finally:
            if saved_lp is None:
                sys.modules.pop("agent.learn_prompt", None)
            else:
                sys.modules["agent.learn_prompt"] = saved_lp

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
