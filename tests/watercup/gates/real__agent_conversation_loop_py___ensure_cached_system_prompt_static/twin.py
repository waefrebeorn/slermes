"""twin for agent/conversation_loop.py:_ensure_cached_system_prompt_static."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_loop.py"
    PY_FN = "_ensure_cached_system_prompt_static"
    C_FN = "_ensure_cached_system_prompt_static"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("agent.system_prompt")
        calls = []
        stub.reconstruct_static_prefix = lambda agent, system_message=None, log_label="": calls.append(log_label)
        saved_sp = sys.modules.get("agent.system_prompt")
        agent = types.SimpleNamespace()
        try:
            if saved_sp is not None:
                _saved_fn = getattr(saved_sp, "reconstruct_static_prefix", None)
                saved_sp.reconstruct_static_prefix = stub.reconstruct_static_prefix
            else:
                sys.modules["agent.system_prompt"] = stub
                _saved_fn = None
            r = self._fn(agent)
            return "called" if calls else "silent"
        finally:
            if saved_sp is None:
                sys.modules.pop("agent.system_prompt", None)
            elif _saved_fn is not None:
                saved_sp.reconstruct_static_prefix = _saved_fn

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
