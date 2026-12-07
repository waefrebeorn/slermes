"""twin for agent/context_compressor.py:_fresh_compaction_message_copy."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_fresh_compaction_message_copy"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(dict(fx.get("message") or {}))
        parts = []
        for k in r:
            v = r[k]
            parts.append("%s=%s" % (k, v if not isinstance(v, (dict, list)) else "other"))
        return ",".join(parts)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
