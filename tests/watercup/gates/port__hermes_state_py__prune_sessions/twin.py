"""twin for hermes_state.py:prune_sessions."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_state.py"
    PY_FN = "prune_sessions"
    C_FN = "prune_sessions"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "prune_sessions" in vars(_v):
                if getattr(_v, "__abstractmethods__", None):
                    continue
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        _outcome = types.SimpleNamespace(deleted_ids=[])
        obj._store = types.SimpleNamespace(
            maintenance=types.SimpleNamespace(prune_sessions=lambda *a, **kw: _outcome),
            scope=types.SimpleNamespace(profile_dir=Path(tempfile.mkdtemp())))
        _fake_ret = types.ModuleType("session_retention")
        _fake_ret.after_sessions_removed = lambda *a, **kw: None
        _saved_ret = sys.modules.get("session_retention")
        sys.modules["session_retention"] = _fake_ret
        try:
            r = obj.prune_sessions(older_than_days=90)
            return str(r)[:40]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        finally:
            if _saved_ret is None:
                sys.modules.pop("session_retention", None)
            else:
                sys.modules["session_retention"] = _saved_ret

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
