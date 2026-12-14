"""twin for agent/auxiliary_client.py:_is_anthropic_compatible_host."""
import json
import os
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_openai_url.py"
    PY_FN = "_is_anthropic_compatible_host"
    C_FN = "auxc_is_anthropic_compatible_host_url"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return "1" if self._fn(fx.get("u") or "") else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
