"""twin for agent/conversation_compression.py:_install_compression_cancelled_check."""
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
    PY_FN = "_install_compression_cancelled_check"
    C_FN = "_install_compression_cancelled_check"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        comp = types.SimpleNamespace()
        check = lambda: True
        self._fn(comp, check, int(fx.get("generation") or 0))
        return "%s" % comp._compression_cancelled_check_owner if comp._compression_cancelled_check is check else "lost"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
