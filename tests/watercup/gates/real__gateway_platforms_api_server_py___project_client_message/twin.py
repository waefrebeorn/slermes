"""twin for gateway/platforms/api_server.py:_project_client_message."""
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
    PY_FN = "_project_client_message"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import agent.compaction_display as _cd
        saved = (_cd.project_compaction_message_for_display, _cd._COMPACTION_INTERNAL_FIELDS)
        try:
            _cd.project_compaction_message_for_display = lambda m: fx.get("projected")
            _cd._COMPACTION_INTERNAL_FIELDS = list(fx.get("internal_fields") or [])
            r = self._fn(fx.get("message") or {})
            parts = []
            for k in r:
                v = r[k]
                parts.append("%s=%s" % (k, v if not isinstance(v, (dict, list)) else "other"))
            return ",".join(parts)
        finally:
            (_cd.project_compaction_message_for_display, _cd._COMPACTION_INTERNAL_FIELDS) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
