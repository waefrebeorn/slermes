"""twin for agent/auxiliary_client.py:_recover_provider_pool."""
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
    PY_FN = "_recover_provider_pool"
    C_FN = "_recover_provider_pool"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_pool_fn = getattr(mod, "pool_for_aux_provider", None)
        saved_norm = getattr(mod, "_normalize_aux_provider", None)
        def _boom(*a, **kw):
            raise RuntimeError("no pool")
        try:
            if saved_norm is not None:
                mod._normalize_aux_provider = lambda p: p
            if saved_pool_fn is not None:
                mod.pool_for_aux_provider = _boom
            return str(self._fn(fx.get("provider") or "testprov", RuntimeError("x")))
        finally:
            if saved_norm is not None:
                mod._normalize_aux_provider = saved_norm
            if saved_pool_fn is not None:
                mod.pool_for_aux_provider = saved_pool_fn

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
