"""twin for agent/conversation_compression.py:run_compress_context_with_progress_timeout."""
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
    PY_FN = "run_compress_context_with_progress_timeout"
    C_FN = "run_compress_context_with_progress_timeout"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        def _worker(fence):
            return ([{"role": "user", "content": "x"}], "sysout")
        msgs, sp = self._fn(worker=_worker, messages=[], system_prompt_fallback="fb", idle_timeout_seconds=5.0, total_ceiling_seconds=5.0, stall_fallback=False)
        return "%s|%d" % (sp, len(msgs))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
