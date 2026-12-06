"""twin for agent/auxiliary_client.py:_complete_fallback_destination."""
import json
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_complete_fallback_destination"
    C_FN = "auxc_complete_fallback_destination_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import hermes_cli.runtime_provider as _rp
        saved = _rp.resolve_runtime_provider
        try:
            _rp.resolve_runtime_provider = lambda **kw: {"api_mode": fx.get("runtime_mode") or ""}
            r = self._fn(fx.get("p") or "", fx.get("u") or "", fx.get("api_mode"), fx.get("m"))
            return "|".join(str(x or "") for x in (r.provider, r.base_url, r.api_mode, r.model))
        finally:
            _rp.resolve_runtime_provider = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
