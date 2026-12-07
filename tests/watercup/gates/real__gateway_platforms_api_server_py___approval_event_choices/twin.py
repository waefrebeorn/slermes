"""twin for gateway/platforms/api_server.py:_approval_event_choices."""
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
    PY_FN = "_approval_event_choices"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(smart_denied=bool(fx.get("smart_denied")), allow_session=bool(fx.get("allow_session")), allow_permanent=bool(fx.get("allow_permanent")))
        return ",".join(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
