"""twin for agent/auxiliary_client.py:_fallback_destination."""
import json
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_fallback_destination"
    C_FN = "auxc_fallback_destination_from_entry_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import types as _types
        import hermes_cli.runtime_provider as _rp
        saved_rp = _rp.resolve_runtime_provider
        saved_entry = mod._fallback_chain_entry
        client = _types.SimpleNamespace(base_url=fx.get("client_base") or "")
        att = fx.get("attached")
        if isinstance(att, dict):
            client._hermes_fallback_destination = mod._FallbackDestination(att.get("provider", ""), att.get("base_url", ""), att.get("api_mode"), att.get("model"))
        try:
            _rp.resolve_runtime_provider = lambda **kw: {"api_mode": fx.get("runtime_mode") or ""}
            mod._fallback_chain_entry = lambda task, label: fx.get("entry")
            r = self._fn(fx.get("task"), client, fx.get("fb_model"), fx.get("label") or "")
            return "|".join(str(x or "") for x in (r.provider, r.base_url, r.api_mode, r.model))
        finally:
            _rp.resolve_runtime_provider = saved_rp
            mod._fallback_chain_entry = saved_entry

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
