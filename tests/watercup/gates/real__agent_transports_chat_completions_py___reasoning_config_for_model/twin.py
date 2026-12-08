"""twin for agent/transports/chat_completions.py:_reasoning_config_for_model."""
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
    PY_FN = "_reasoning_config_for_model"
    C_FN = "_reasoning_config_for_model"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._reasoning_config_for_model
            a = f("gpt-5", {"effort": "ultra"})
            b = f("gpt-5", {"effort": "low"})
            c = f("gpt-5", None)
            def _eff(r):
                return r.get("effort") if isinstance(r, dict) else r
            return "%s|%s|%s" % (_eff(a), _eff(b), _eff(c))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
