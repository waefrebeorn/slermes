"""twin for agent/auxiliary_client.py:_fallback_destination_from_entry."""
import json
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_fallback_destination_from_entry"
    C_FN = "auxc_fallback_destination_from_entry_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import types as _types
        import hermes_cli.runtime_provider as _rp
        saved = _rp.resolve_runtime_provider
        client = _types.SimpleNamespace(base_url=fx.get("client_base") or "")
        try:
            _rp.resolve_runtime_provider = lambda **kw: {"api_mode": fx.get("runtime_mode") or ""}
            r = self._fn(fx.get("entry") or {}, client, fx.get("fb_model"))
            return "|".join(str(x or "") for x in (r.provider, r.base_url, r.api_mode, r.model))
        finally:
            _rp.resolve_runtime_provider = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
