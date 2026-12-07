"""twin for hermes_cli/kanban.py:_cmd_claim."""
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
    PY_FN = "_cmd_claim"
    C_FN = "_cmd_claim"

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
            _task = types.SimpleNamespace(id="t1")
            _kb_stub.claim_task = lambda conn, tid, ttl_seconds=None: _task
            _kbw_stub.resolve_workspace = lambda task: Path("/tmp/ws")
            _kbw_stub.set_workspace_path = lambda conn, tid, p: None
            args = types.SimpleNamespace(task_id="t1", ttl=None)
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
