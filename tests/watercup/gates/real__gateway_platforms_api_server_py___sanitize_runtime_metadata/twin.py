"""twin for gateway/platforms/api_server.py:_sanitize_runtime_metadata."""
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
    PY_FN = "_sanitize_runtime_metadata"
    C_FN = "gw_apis_clean_runtime_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        R = object.__new__(mod.APIServerAdapter)
        r = R._sanitize_runtime_metadata(runtime=fx.get("runtime"), requested_runtime=fx.get("requested_runtime"), route_source=fx.get("route_source_default") or "global", model_lock=fx.get("model_lock") or "")
        req = r.get("requested") or {}
        return "%s|%s|%s|%s|%s|%s" % (r.get("provider") or "", r.get("model") or "", r.get("route_source") or "", req.get("model") or "none", req.get("provider") or "none", r.get("model_lock") or "none")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
