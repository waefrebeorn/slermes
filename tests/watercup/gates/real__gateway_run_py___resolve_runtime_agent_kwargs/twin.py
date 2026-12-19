"""twin for gateway/run.py:_resolve_runtime_agent_kwargs."""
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
    PY_FN = "_resolve_runtime_agent_kwargs"
    C_FN = "*gw_runtime_kwargs_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import hermes_cli.runtime_provider as _rp
        saved = (_rp.resolve_runtime_with_fallback, _rp.format_runtime_provider_error, _rp._get_model_config, mod._load_gateway_config, mod.pre_agent_fallback_notice)
        def _resolve(cfg, target_model=None, **kw):
            if fx.get("raises"):
                raise RuntimeError("boom")
            return (fx.get("runtime") or {}, fx.get("fallback"))
        try:
            _rp.resolve_runtime_with_fallback = _resolve
            _rp.format_runtime_provider_error = lambda e: "ERR"
            _rp._get_model_config = lambda: fx.get("model_cfg") or {}
            mod._load_gateway_config = lambda: {}
            mod.pre_agent_fallback_notice = lambda *a, **kw: fx.get("notice") or ""
            r = self._fn()
            return json.dumps(r)
        except RuntimeError as exc:
            return "raise:" + str(exc)
        finally:
            (_rp.resolve_runtime_with_fallback, _rp.format_runtime_provider_error, _rp._get_model_config, mod._load_gateway_config, mod.pre_agent_fallback_notice) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
