"""twin for agent/auxiliary_client.py:__call__."""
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
    PY_FN = "_OpenAIProxy.__call__"
    C_FN = "auxc_proxy_call_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._load_openai_cls
        class _Fake:
            def __init__(self, *a, **kw):
                self.args = a
        try:
            if fx.get("load_ok"):
                mod._load_openai_cls = lambda: _Fake
                r = mod.OpenAI("tag")
                return "forwarded"
            def _boom():
                raise ImportError("no openai")
            mod._load_openai_cls = _boom
            try:
                mod.OpenAI("tag")
                return "forwarded"
            except Exception:
                return "raise"
        finally:
            mod._load_openai_cls = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
