"""twin for agent/transports/codex.py:_resolve_issuer_kind."""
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
    PY_FN = "_resolve_issuer_kind"
    C_FN = "_resolve_issuer_kind"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved = sys.modules.get("agent.codex_responses_adapter")
            fake = types.ModuleType("agent.codex_responses_adapter")
            seen = {}
            def _classify(**kw):
                seen.update(kw)
                return "kind-y"
            fake._classify_responses_issuer = _classify
            fake.responses_endpoint_quirks = lambda url: types.SimpleNamespace(replay_item_ids=True, profile_reasoning=False)
            Transport = vars(mod).get("ResponsesApiTransport")
            obj = object.__new__(Transport)
            try:
                sys.modules["agent.codex_responses_adapter"] = fake
                r = obj._resolve_issuer_kind({"is_xai_responses": True, "base_url": "https://x"})
                return "%s:%s:%s" % (r, obj._last_issuer_kind == "kind-y", seen.get("is_xai_responses"))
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
