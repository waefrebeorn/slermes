"""twin for agent/agent_runtime_helpers.py:looks_like_codex_intermediate_ack."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/agent_runtime_helpers.py"
    PY_FN = "looks_like_codex_intermediate_ack"
    C_FN = "looks_like_codex_intermediate_ack"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(api_mode=fx.get("api_mode") or "chat_completions", _strip_think_blocks=lambda s: s)
        msgs = fx.get("messages") or [{"role": "user", "content": "do it"}]
        return str(self._fn(agent, fx.get("user_message") or "do it", fx.get("assistant_content") or "On it", msgs))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
