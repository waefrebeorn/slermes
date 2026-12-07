"""twin for agent/auxiliary_client.py:_client_cache_key."""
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
    PY_FN = "_client_cache_key"
    C_FN = "auxc_client_cache_key_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_home = getattr(mod, "hermes_home_key", None)
        saved_hint = mod._pool_cache_hint
        saved_borrow = mod._borrowed_main_credential_key
        saved_prefers = mod._task_prefers_fast_model
        def _disc(field, value):
            if field == "api_key" and callable(value):
                return "callable"
            if field == "api_key" and isinstance(value, str) and value:
                return "digest"
            return value
        try:
            if saved_home is not None:
                mod.hermes_home_key = lambda: fx.get("home_key") or ""
            mod._pool_cache_hint = lambda provider, main_runtime=None: fx.get("pool_hint") or ""
            mod._borrowed_main_credential_key = lambda *a, **kw: tuple(fx.get("borrowed_tuple") or ())
            mod._task_prefers_fast_model = lambda task: bool(fx.get("prefers_fast"))
            _saved_disc = mod._runtime_cache_discriminator
            mod._runtime_cache_discriminator = _disc
            try:
                key = self._fn(fx.get("provider") or "", async_mode=bool(fx.get("async_mode")), base_url=fx.get("base_url"), api_key=(lambda: "tok") if fx.get("api_key_callable") else fx.get("api_key"), api_mode=fx.get("api_mode"), main_runtime=fx.get("runtime"), is_vision=bool(fx.get("is_vision")), task=fx.get("task"), model=fx.get("model"))
            finally:
                mod._runtime_cache_discriminator = _saved_disc
            parts = []
            for comp in key:
                if isinstance(comp, tuple):
                    parts.append("|".join(str(x) for x in comp))
                elif comp is True:
                    parts.append("1")
                elif comp is False:
                    parts.append("0")
                else:
                    parts.append(str(comp))
            return "|".join(parts)
        finally:
            if saved_home is not None:
                mod.hermes_home_key = saved_home
            mod._pool_cache_hint = saved_hint
            mod._borrowed_main_credential_key = saved_borrow
            mod._task_prefers_fast_model = saved_prefers

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
