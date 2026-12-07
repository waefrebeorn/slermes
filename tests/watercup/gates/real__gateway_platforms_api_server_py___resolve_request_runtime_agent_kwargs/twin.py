"""twin for gateway/platforms/api_server.py:_resolve_request_runtime_agent_kwargs."""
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
    PY_FN = "_resolve_request_runtime_agent_kwargs"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import hermes_cli.runtime_provider as _rp
        saved = (_rp.resolve_runtime_provider, _rp.format_runtime_provider_error)
        try:
            def _resolve(requested=None, target_model=None):
                if fx.get("raises"):
                    raise RuntimeError("resolve boom")
                return dict(fx.get("runtime") or {})
            _rp.resolve_runtime_provider = _resolve
            _rp.format_runtime_provider_error = lambda exc: fx.get("formatted_error") or ""
            try:
                r = self._fn(fx.get("provider") or "", fx.get("target_model"))
            except RuntimeError as exc:
                return "raise:" + str(exc)
            parts = []
            for k in ("api_key", "base_url", "provider", "api_mode", "command"):
                parts.append("%s=%s" % (k, r.get(k)))
            parts.append("args=[%s]" % ",".join(str(a) for a in r.get("args") or []))
            return "|".join(parts)
        finally:
            (_rp.resolve_runtime_provider, _rp.format_runtime_provider_error) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
