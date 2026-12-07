"""twin for gateway/platforms/api_server.py:_apply_runtime_agent_overrides."""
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
    PY_FN = "_apply_runtime_agent_overrides"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        runtime = dict(fx.get("runtime") or {})
        r = self._fn(runtime, fx.get("overrides"))
        parts = []
        for k in ("api_key", "base_url", "provider", "api_mode", "command", "args", "credential_pool", "capabilities", "request_overrides"):
            if k in r and r[k] is not None:
                v = r[k]
                if isinstance(v, list):
                    parts.append("%s=[%s]" % (k, ",".join(str(x) for x in v)))
                else:
                    parts.append("%s=%s" % (k, v))
        return ",".join(parts)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
