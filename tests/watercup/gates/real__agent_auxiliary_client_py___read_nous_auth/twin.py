"""twin for agent/auxiliary_client.py:_read_nous_auth."""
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
    PY_FN = "_read_nous_auth"
    C_FN = "*auxc_read_nous_auth_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import types as _types
        saved_select = mod._select_pool_entry
        saved_path = mod._auth_json_path
        tmp = Path(tempfile.mkdtemp(prefix="wc_nousauth_")) / "auth.json"
        try:
            e = fx.get("entry")
            entry = _types.SimpleNamespace(**e) if isinstance(e, dict) else None
            mod._select_pool_entry = lambda provider, model=None: (bool(fx.get("pool")), entry)
            if fx.get("auth_file"):
                tmp.write_text(fx["auth_file"], encoding="utf-8")
            mod._auth_json_path = lambda: tmp
            r = self._fn()
            return "none" if r is None else json.dumps(r)
        finally:
            mod._select_pool_entry = saved_select
            mod._auth_json_path = saved_path

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
