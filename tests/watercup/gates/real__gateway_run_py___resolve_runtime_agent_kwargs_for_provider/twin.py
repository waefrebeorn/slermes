"""twin for gateway/run.py:_resolve_runtime_agent_kwargs_for_provider."""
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
    PY_FN = "_resolve_runtime_agent_kwargs_for_provider"
    C_FN = "*gw_runtime_kwargs_provider_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import hermes_cli.runtime_provider as _rp
        saved = (_rp.resolve_runtime_provider, _rp.format_runtime_provider_error)
        def _resolve(requested=None, target_model=None):
            return fx.get("runtime") or {}
        try:
            _rp.resolve_runtime_provider = _resolve
            _rp.format_runtime_provider_error = lambda e: "ERR"
            return json.dumps(self._fn(fx.get("provider") or "", fx.get("target")))
        finally:
            (_rp.resolve_runtime_provider, _rp.format_runtime_provider_error) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
