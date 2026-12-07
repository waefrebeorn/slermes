"""twin for agent/prompt_builder.py:_agents_md_directory_chain."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/prompt_builder.py"
    PY_FN = "_agents_md_directory_chain"
    C_FN = "_agents_md_directory_chain"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(Path(tempfile.mkdtemp()))
        return "count:%d" % len(r) if isinstance(r, list) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
