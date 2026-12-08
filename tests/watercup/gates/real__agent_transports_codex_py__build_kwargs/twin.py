"""twin for agent/transports/codex.py:build_kwargs."""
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
    PY_FN = "build_kwargs"
    C_FN = "build_kwargs"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved = sys.modules.get("agent.codex_responses_adapter")
            fake = types.ModuleType("agent.codex_responses_adapter")
            fake._chat_messages_to_responses_input = lambda msgs, **kw: list(msgs)
            fake._wire_model_identity = lambda m: m
            fake.responses_endpoint_quirks = lambda url: types.SimpleNamespace(replay_item_ids=True, profile_reasoning=False, prompt_cache_key=True)
            fake.apply_developer_instructions_if_needed = lambda *a, **k: None
            fake._responses_tools = lambda tools: tools
            fake._classify_responses_issuer = lambda **kw: "kind-x"
            fake.openai_reasoning_family = lambda model: None
            Transport = vars(mod).get("ResponsesApiTransport")
            obj = object.__new__(Transport)
            try:
                sys.modules["agent.codex_responses_adapter"] = fake
                kw = obj.build_kwargs("gpt-5", [{"role": "system", "content": "Be helpful"}, {"role": "user", "content": "hi"}], tools=[{"name": "lookup"}], session_id="sess-1")
                return "%s:%s:%d:%s:%s" % (kw["model"], kw["instructions"], len(kw["input"]), kw.get("tool_choice"), kw["reasoning"]["effort"])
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
