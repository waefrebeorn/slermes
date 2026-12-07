"""twin for gateway/run.py:_credential_pool_for_provider."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_credential_pool_for_provider"
    C_FN = "gw_credential_pool_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._resolve_runtime_agent_kwargs_for_provider
        def _resolve(p):
            if fx.get("raises"):
                raise RuntimeError("boom")
            return {"credential_pool": fx.get("pool")}
        try:
            mod._resolve_runtime_agent_kwargs_for_provider = _resolve
            r = self._fn(fx.get("provider"))
            return "none" if r is None else str(r)
        finally:
            mod._resolve_runtime_agent_kwargs_for_provider = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
