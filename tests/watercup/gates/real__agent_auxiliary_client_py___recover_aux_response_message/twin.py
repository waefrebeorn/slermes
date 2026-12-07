"""twin for agent/auxiliary_client.py:_recover_aux_response_message."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_recover_aux_response_message"
    C_FN = "*auxc_recover_aux_response_message_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("response"))
        if r is None:
            return "none"
        if isinstance(r, dict):
            return json.dumps(r)
        ch = r.choices[0]
        return json.dumps({"choices": [{"message": {"content": ch.message.content}, "finish_reason": ch.finish_reason}]})

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
