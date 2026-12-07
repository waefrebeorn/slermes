"""twin for agent/chat_completion_helpers.py:_is_openai_codex_backend."""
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
    PY_FN = "_is_openai_codex_backend"
    C_FN = "_is_openai_codex_backend"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(provider=fx.get("provider") or "openai-codex", api_mode=fx.get("api_mode") or "codex_responses", model="m1", base_url=None)
        return str(self._fn(agent))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
