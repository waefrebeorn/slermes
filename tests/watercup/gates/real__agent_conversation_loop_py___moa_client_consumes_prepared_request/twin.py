"""twin for agent/conversation_loop.py:_moa_client_consumes_prepared_request."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_loop.py"
    PY_FN = "_moa_client_consumes_prepared_request"
    C_FN = "_moa_client_consumes_prepared_request"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        client = types.SimpleNamespace(chat=types.SimpleNamespace(completions=types.SimpleNamespace(prepare=lambda: None)))
        return str(self._fn(client))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
