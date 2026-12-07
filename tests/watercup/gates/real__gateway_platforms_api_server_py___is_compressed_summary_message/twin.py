"""twin for gateway/platforms/api_server.py:_is_compressed_summary_message."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/api_server.py"
    PY_FN = "_is_compressed_summary_message"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import session_rules.turns as _turns
        saved = _turns.is_compaction_summary_message
        try:
            _turns.is_compaction_summary_message = lambda m: bool(fx.get("is_summary")) and isinstance(m, dict)
            return "1" if self._fn(fx.get("message")) else "0"
        finally:
            _turns.is_compaction_summary_message = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
