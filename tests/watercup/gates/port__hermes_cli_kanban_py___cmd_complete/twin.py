"""twin for hermes_cli/kanban.py:_cmd_complete."""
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
    PY_FN = "_cmd_complete"
    C_FN = "_cmd_complete"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import contextlib as _cl
        @_cl.contextmanager
        def _fake_close(*a, **kw):
            yield object()
        _saved = {k: getattr(mod, k, None) for k in ("kb", "kbc", "kbw", "kbd")}
        _extra_saved = {}
        class _Stub:
            def __getattr__(self, name):
                return lambda *a, **kw: []
        _kb_stub = _Stub()
        _kbc_stub = types.SimpleNamespace(connect_closing=_fake_close)
        _kbw_stub = _Stub()
        _kbd_stub = _Stub()
        try:
            mod.kb = _kb_stub
            mod.kbc = _kbc_stub
            mod.kbw = _kbw_stub
            if _saved.get("kbd") is not None:
                mod.kbd = _kbd_stub
            _kb_stub.complete_task = lambda conn, tid, *a, **kw: True
            _kb_stub.get_task = lambda conn, tid: types.SimpleNamespace(status="done", goal_mode=False)
            _extra_saved["_require_ids"] = getattr(mod, "_require_ids", None)
            mod._require_ids = lambda args: ((fx.get("ids") or ["t1"]), 0)
            _extra_saved["_parse_metadata_flag"] = getattr(mod, "_parse_metadata_flag", None)
            mod._parse_metadata_flag = lambda raw: ({}, 0)
            args = types.SimpleNamespace(summary=None, metadata=None, result=None, goal_mode=None)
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
