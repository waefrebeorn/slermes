"""twin for hermes_cli/kanban.py:_cmd_assign."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban.py"
    PY_FN = "_cmd_assign"
    C_FN = "_cmd_assign"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import contextlib as _cl
        @_cl.contextmanager
        def _fake_close(*a, **kw):
            yield object()
        _saved = {k: getattr(mod, k, None) for k in ("kb", "kbc", "kbw")}
        _kb_stub = types.SimpleNamespace()
        _kbc_stub = types.SimpleNamespace(connect_closing=_fake_close)
        _kbw_stub = types.SimpleNamespace()
        _extra_saved = {}
        try:
            mod.kb = _kb_stub
            mod.kbc = _kbc_stub
            mod.kbw = _kbw_stub
            _kb_stub.assign_task = lambda conn, tid, prof: True
            _extra_saved["_none_profile"] = getattr(mod, "_none_profile", None)
            mod._none_profile = lambda p: p
            args = types.SimpleNamespace(profile=fx.get("profile") or "p1", task_id=fx.get("task_id") or "t1")
            return str(self._fn(args))
        finally:
            for _k, _v in _saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)
            for _k, _v in _extra_saved.items():
                setattr(mod, _k, _v)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
