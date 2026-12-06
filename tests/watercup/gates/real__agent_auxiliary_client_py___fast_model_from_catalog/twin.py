"""twin for agent/auxiliary_client.py:_fast_model_from_catalog."""
import json
import os
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_fast_model_from_catalog"
    C_FN = "*auxc_fast_model_from_catalog_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import hermes_cli.models_pricing as _mp
        import hermes_cli.auth as _auth
        saved_fetch = _mp.fetch_models_with_pricing
        saved_creds = _auth.resolve_api_key_provider_credentials
        try:
            _auth.resolve_api_key_provider_credentials = lambda pid: {"api_key": "k", "base_url": "https://api.example.com"}
            _mp.fetch_models_with_pricing = lambda **kw: {cid: {} for cid in fx.get("catalog", [])}
            return self._fn(fx.get("p") or "acme")
        finally:
            _mp.fetch_models_with_pricing = saved_fetch
            _auth.resolve_api_key_provider_credentials = saved_creds

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
