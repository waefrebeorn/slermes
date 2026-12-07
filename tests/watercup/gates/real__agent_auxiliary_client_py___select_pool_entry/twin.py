"""twin for agent/auxiliary_client.py:_select_pool_entry."""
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
    PY_FN = "_select_pool_entry"
    C_FN = "*auxc_select_pool_entry_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._load_pool_with_credentials
        class _Pool:
            def select(self, model=None):
                if fx.get("raises"):
                    raise RuntimeError("boom")
                e = fx.get("selected")
                return types.SimpleNamespace(**e) if isinstance(e, dict) else None
        try:
            mod._load_pool_with_credentials = (lambda provider, _sfx="": _Pool()) if fx.get("present") else (lambda provider, _sfx="": None)
            present, entry = self._fn(fx.get("p") or "prov", fx.get("model"))
            if not present:
                return "0|none"
            return "1|" + (json.dumps({k: getattr(entry, k) for k in fx.get("selected", {})}) if entry is not None else "none")
        finally:
            mod._load_pool_with_credentials = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
