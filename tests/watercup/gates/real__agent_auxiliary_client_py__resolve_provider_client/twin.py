"""twin for agent/auxiliary_client.py:resolve_provider_client."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "resolve_provider_client"
    C_FN = "resolve_provider_client"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {k: getattr(mod, k, None) for k in ("_validate_proxy_env_urls", "_normalize_aux_provider", "_try_custom_endpoint")}
        try:
            if saved.get("_validate_proxy_env_urls") is not None:
                mod._validate_proxy_env_urls = lambda: None
            if saved.get("_normalize_aux_provider") is not None:
                mod._normalize_aux_provider = lambda p: (p or "").strip().lower()
            if saved.get("_try_custom_endpoint") is not None:
                mod._try_custom_endpoint = lambda: (None, None)
            client, model = self._fn(fx.get("provider") or "unknownprov-xyz")
            return "%s|%s" % (client, model)
        finally:
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
