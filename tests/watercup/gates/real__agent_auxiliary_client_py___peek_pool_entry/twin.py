"""twin for agent/auxiliary_client.py:_peek_pool_entry."""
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
    PY_FN = "_peek_pool_entry"
    C_FN = "*auxc_peek_pool_entry_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_load = mod._load_pool_with_credentials
        def _ns(d):
            return types.SimpleNamespace(**d) if isinstance(d, dict) else None
        cur, pk, pkm = _ns(fx.get("current")), _ns(fx.get("peek")), _ns(fx.get("peek_model"))
        class _Pool:
            def current(self):
                return cur
            def peek(self, model=None):
                return pkm if model else pk
        try:
            mod._load_pool_with_credentials = lambda provider, _sfx="": _Pool()
            r = self._fn(fx.get("p") or "prov", None, fx.get("model"))
            return "none" if r is None else str(getattr(r, "id", "") or "none")
        finally:
            mod._load_pool_with_credentials = saved_load

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
