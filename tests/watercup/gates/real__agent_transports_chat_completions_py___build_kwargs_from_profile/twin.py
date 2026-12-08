"""twin for agent/transports/chat_completions.py:_build_kwargs_from_profile."""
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
    PY_MODULE = "agent/transports/chat_completions.py"
    PY_FN = "_build_kwargs_from_profile"
    C_FN = "_build_kwargs_from_profile"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Transport = vars(mod).get("ChatCompletionsTransport")
            obj = object.__new__(Transport)
            profile = types.SimpleNamespace(
                fixed_temperature=None,
                prepare_messages=lambda msgs: msgs,
                get_max_tokens=lambda model: None,
                build_api_kwargs_extras=lambda **kw: ({}, {}),
                build_extra_body=lambda **kw: {},
                supports_prompt_cache_key=False,
            )
            kw = obj._build_kwargs_from_profile(profile, "gpt-5", [{"role": "user", "content": "hi"}], None, {"temperature": 0.7, "base_url": "https://api.openai.com/v1", "session_id": "s1"})
            return "%s:%s:%s" % (kw["model"], kw.get("temperature"), "prompt_cache_key" in kw)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
