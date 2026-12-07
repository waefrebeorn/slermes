"""twin for hermes_cli/kanban.py:_cmd_promote."""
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
    PY_FN = "_cmd_promote"
    C_FN = "_cmd_promote"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import contextlib as _cl
        @_cl.contextmanager
        def _fake_close(*a, **kw):
            yield object()
        _saved = {k: getattr(mod, k, None) for k in ("kb", "kbc", "kbw", "kbd", "kbn")}
        _extra_saved = {}
        class _Stub:
            def __getattr__(self, name):
                return lambda *a, **kw: []
        _kb_stub = _Stub()
        _kbc_stub = types.SimpleNamespace(connect_closing=_fake_close)
        _kbw_stub = _Stub()
        _kbd_stub = _Stub()
        _kbn_stub = _Stub()
        try:
            mod.kb = _kb_stub
            mod.kbc = _kbc_stub
            mod.kbw = _kbw_stub
            mod.kbd = _kbd_stub
            mod.kbn = _kbn_stub
            _kb_stub.promote_task = lambda conn, tid, actor=None, reason=None, dry_run=False: (True, None)
            _extra_saved["_bulk_ids"] = getattr(mod, "_bulk_ids", None)
            mod._bulk_ids = lambda args: fx.get("ids") or ["t1"]
            _extra_saved["_profile_author"] = getattr(mod, "_profile_author", None)
            mod._profile_author = lambda: "me"
            _extra_saved["_joined_words"] = getattr(mod, "_joined_words", None)
            mod._joined_words = lambda words: " ".join(words or [])
            args = types.SimpleNamespace(reason=fx.get("reason") or ["why"], dry_run=False, json=False)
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
