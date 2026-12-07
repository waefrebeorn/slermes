"""twin for agent/agent_runtime_helpers.py:fill_empty_non_final_wire_payload."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/agent_runtime_helpers.py"
    PY_FN = "fill_empty_non_final_wire_payload"
    C_FN = "fill_empty_non_final_wire_payload"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        msg = dict(fx.get("msg") or {"role": "user", "content": ""})
        r = self._fn(msg, is_final=False)
        return "%s|%s" % (r, bool(msg.get("content")))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
