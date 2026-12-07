"""twin for agent/conversation_compression.py:_retry_compression_on_fallback_chain."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_compression.py"
    PY_FN = "_retry_compression_on_fallback_chain"
    C_FN = "_retry_compression_on_fallback_chain"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        calls = []
        def _worker(fence):
            calls.append("ran")
            return ([{"role": "user", "content": "x"}], "sp")
        r = self._fn(worker=_worker, messages=[], system_prompt_fallback="sp", idle_timeout_seconds=1.0, total_ceiling_seconds=1.0, precommit_deadline_monotonic=0.0)
        return "None" if r is None else "ran:%s" % str(len(calls))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
