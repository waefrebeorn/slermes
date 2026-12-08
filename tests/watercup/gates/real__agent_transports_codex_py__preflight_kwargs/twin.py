"""twin for agent/transports/codex.py:preflight_kwargs."""
import io
import json
import logging
import os
import queue
import re
import sqlite3
import sys
import tempfile
import threading
import time
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/transports/codex.py"
    PY_FN = "preflight_kwargs"
    C_FN = "preflight_kwargs"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved = sys.modules.get("agent.codex_responses_adapter")
            fake = types.ModuleType("agent.codex_responses_adapter")
            fake._preflight_codex_api_kwargs = lambda kw, **k: {**kw, "prompt_cache_key": "k" * 100}
            Transport = vars(mod).get("ResponsesApiTransport")
            obj = object.__new__(Transport)
            try:
                sys.modules["agent.codex_responses_adapter"] = fake
                out = obj.preflight_kwargs({"model": "m"})
                v = out.get("prompt_cache_key") or ""
                return "%d:%s" % (len(v), v.startswith("pck_"))
            finally:
                if saved is None:
                    sys.modules.pop("agent.codex_responses_adapter", None)
                else:
                    sys.modules["agent.codex_responses_adapter"] = saved
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
