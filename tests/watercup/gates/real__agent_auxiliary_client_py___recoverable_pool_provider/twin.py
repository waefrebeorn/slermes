"""twin for agent/auxiliary_client.py:_recoverable_pool_provider."""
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
    PY_FN = "_recoverable_pool_provider"
    C_FN = "*auxc_recoverable_pool_provider_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import types as _types
        saved_host = getattr(mod, "_provider_for_host", None)
        client = _types.SimpleNamespace(base_url=fx.get("client_base") or "", api_key=fx.get("client_key"))
        try:
            if saved_host is not None:
                mod._provider_for_host = lambda url, table: fx.get("known")
            r = self._fn(fx.get("resolved") or "", client, fx.get("runtime"), same_path=bool(fx.get("same_path")))
            return "none" if r is None else r
        finally:
            if saved_host is not None:
                mod._provider_for_host = saved_host

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
