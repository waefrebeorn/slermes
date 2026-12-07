"""twin for agent/auxiliary_client.py:_describe_openrouter_unavailable."""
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
    PY_FN = "_describe_openrouter_unavailable"
    C_FN = "*auxc_describe_openrouter_unavailable_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_settings = mod._aux_openrouter_settings
        saved_select = mod._select_pool_entry
        saved_key = mod._pool_runtime_api_key
        saved_scoped = mod._scoped_key_env
        try:
            mod._aux_openrouter_settings = lambda: (bool(fx.get("free_only")), fx.get("cfg_model") or "openrouter/auto")
            mod._select_pool_entry = lambda provider, model=None: (bool(fx.get("pool")), types.SimpleNamespace(runtime_api_key="k") if fx.get("entry") else None)
            mod._pool_runtime_api_key = lambda entry: "k" if fx.get("entry_key") else ""
            mod._scoped_key_env = lambda name: "scoped-key" if fx.get("scoped") else ""
            return self._fn(fx.get("model"))
        finally:
            mod._aux_openrouter_settings = saved_settings
            mod._select_pool_entry = saved_select
            mod._pool_runtime_api_key = saved_key
            mod._scoped_key_env = saved_scoped

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
