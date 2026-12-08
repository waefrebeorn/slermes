"""twin for agent/transports/codex.py:convert_messages."""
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
    PY_FN = "convert_messages"
    C_FN = "convert_messages"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved = sys.modules.get("agent.codex_responses_adapter")
            fake = types.ModuleType("agent.codex_responses_adapter")
            seen = {}
            def _conv(msgs, **kw):
                seen.update(kw)
                return ["converted"]
            fake._chat_messages_to_responses_input = _conv
            fake._wire_model_identity = lambda m: (m or "").lower()
            fake.responses_endpoint_quirks = lambda url: types.SimpleNamespace(replay_item_ids=True, profile_reasoning=False)
            fake._classify_responses_issuer = lambda **kw: "kind-x"
            Transport = vars(mod).get("ResponsesApiTransport")
            obj = object.__new__(Transport)
            try:
                sys.modules["agent.codex_responses_adapter"] = fake
                out = obj.convert_messages([{"role": "user", "content": "hi"}], model="GPT-X", base_url="https://api.openai.com")
                return "%s:%s:%s:%s" % (out, seen.get("drop_replay_item_ids"), seen.get("current_issuer_kind"), obj._last_issuer_model)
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
