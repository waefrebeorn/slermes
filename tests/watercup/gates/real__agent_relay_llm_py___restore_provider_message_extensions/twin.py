"""twin for agent/relay_llm.py:_restore_provider_message_extensions."""
import asyncio
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/relay_llm.py"
    PY_FN = "_restore_provider_message_extensions"
    C_FN = "_restore_provider_message_extensions"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        empty = {"messages": []}
        r = self._fn(empty, {}, baseline=empty, intercepted=empty)
        return "returned" if r is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
