"""twin for gateway/run.py:_resolve_gateway_model_context."""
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
    PY_FN = "_resolve_gateway_model_context"
    C_FN = "gw_model_context_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import hermes_cli.config as _hcfg
        import hermes_cli.route_identity as _ri
        import agent.model_metadata as _mm
        import agent.context_pin as _cp
        saved = (mod._load_gateway_config, mod._resolve_gateway_model, mod._resolve_runtime_agent_kwargs, _hcfg.get_compatible_custom_providers, _ri.should_clear_context_pin, _hcfg.get_custom_provider_context_length, _mm.get_model_context_length, _cp.is_fallback_context_length)
        try:
            mod._load_gateway_config = lambda: fx.get("cfg") or {}
            mod._resolve_gateway_model = lambda: fx.get("resolved") or ""
            mod._resolve_runtime_agent_kwargs = lambda: fx.get("runtime") or {}
            _hcfg.get_compatible_custom_providers = lambda data: fx.get("custom_providers")
            _ri.should_clear_context_pin = lambda *a, **kw: bool(fx.get("pin_clear"))
            _hcfg.get_custom_provider_context_length = lambda **kw: fx.get("custom_ctx")
            _mm.get_model_context_length = lambda *a, **kw: fx.get("detected")
            _cp.is_fallback_context_length = lambda *a, **kw: bool(fx.get("fell"))
            r = self._fn(fx.get("resolved") or None, None)
            return "%s|%s|%s|%s|%s" % (r.model, r.provider, r.base_url, r.context_length, r.context_source)
        finally:
            (mod._load_gateway_config, mod._resolve_gateway_model, mod._resolve_runtime_agent_kwargs, _hcfg.get_compatible_custom_providers, _ri.should_clear_context_pin, _hcfg.get_custom_provider_context_length, _mm.get_model_context_length, _cp.is_fallback_context_length) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
