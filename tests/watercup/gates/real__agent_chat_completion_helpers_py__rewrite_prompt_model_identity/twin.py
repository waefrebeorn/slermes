"""twin for agent/chat_completion_helpers.py:rewrite_prompt_model_identity."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/chat_completion_helpers.py"
    PY_FN = "rewrite_prompt_model_identity"
    C_FN = "rewrite_prompt_model_identity"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(_cached_system_prompt=fx.get("prompt") or "Model: old\nProvider: oldp\nbody")
        self._fn(agent, fx.get("model") or "newm", fx.get("provider") or "newp")
        return str(agent._cached_system_prompt)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
