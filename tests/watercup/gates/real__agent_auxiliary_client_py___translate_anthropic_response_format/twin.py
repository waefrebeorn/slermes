"""twin for agent/auxiliary_client.py:_translate_anthropic_response_format."""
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
    PY_FN = "_translate_anthropic_response_format"
    C_FN = "*auxc_translate_anthropic_response_format_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        kw = json.loads(json.dumps(fx.get("kwargs") or {}))
        self._fn(kw, fx.get("format"))
        return json.dumps(kw)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
