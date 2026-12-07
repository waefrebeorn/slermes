"""twin for agent/auxiliary_client.py:__instancecheck__."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_OpenAIProxy.__instancecheck__"
    C_FN = "auxc_proxy_instancecheck_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._load_openai_cls
        class _Fake:
            pass
        try:
            mod._load_openai_cls = lambda: _Fake
            obj = _Fake() if fx.get("is_instance") else object()
            return "1" if isinstance(obj, mod.OpenAI) else "0"
        finally:
            mod._load_openai_cls = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
