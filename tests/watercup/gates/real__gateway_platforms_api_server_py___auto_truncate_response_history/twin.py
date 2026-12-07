"""twin for gateway/platforms/api_server.py:_auto_truncate_response_history."""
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
    PY_FN = "_auto_truncate_response_history"
    C_FN = "gw_apis_truncate_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import session_rules.turns as _turns
        hist = list(fx.get("history") or [])
        flags = list(fx.get("summary_flags") or [])
        saved = _turns.is_compaction_summary_message
        try:
            def _is_summary(m):
                try:
                    return bool(flags[hist.index(m)])
                except Exception:
                    return False
            _turns.is_compaction_summary_message = _is_summary
            r = self._fn(hist, limit=int(fx.get("limit") or 0))
            return ",".join(str(m.get("id")) for m in r)
        finally:
            _turns.is_compaction_summary_message = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
