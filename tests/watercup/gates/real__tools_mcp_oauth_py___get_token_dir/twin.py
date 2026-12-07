"""twin for tools/mcp/oauth.py:_get_token_dir."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/oauth.py"
    PY_FN = "_get_token_dir"
    C_FN = "_get_token_dir"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(Path(tempfile.mkdtemp()))
        return str(Path(r).name)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
