"""twin for hermes_cli/main.py:_resolve_session_by_name_or_id."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main.py"
    PY_FN = "_resolve_session_by_name_or_id"
    C_FN = "_resolve_session_by_name_or_id"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import contextlib as _cl
        saved_db = mod._session_db
        dir_sess = types.SimpleNamespace(session_id=fx.get("direct_id")) if fx.get("direct_id") else None
        sessions_ns = types.SimpleNamespace(get=lambda key: dir_sess, resolve_by_title=lambda name: fx.get("title_id"), resolve_id=lambda name: fx.get("prefix_id"))
        fake_db = types.SimpleNamespace(persistence=types.SimpleNamespace(sessions=sessions_ns))
        try:
            mod._session_db = lambda: _cl.nullcontext(fake_db)
            r = self._fn(fx.get("name_or_id") or "x")
            return r if r else "none"
        finally:
            mod._session_db = saved_db

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
