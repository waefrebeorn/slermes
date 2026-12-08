"""twin for agent/transports/codex.py:_default_prompt_cache_retention_for_request."""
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
    PY_FN = "_default_prompt_cache_retention_for_request"
    C_FN = "_default_prompt_cache_retention_for_request"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._default_prompt_cache_retention_for_request
            a = f("gpt-5", "https://api.meta.ai")
            b = f("gpt-5", "https://bedrock-mantle.us.api.aws")
            c = f("gpt-4o", "https://bedrock-mantle.us.api.aws")
            d = f("gpt-5", "https://api.openai.com")
            return "%s|%s|%s|%s" % (a, b, c, d)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
