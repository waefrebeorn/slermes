"""twin for hermes_cli/kanban.py:_cmd_notify_unsubscribe."""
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
    PY_FN = "_cmd_notify_unsubscribe"
    C_FN = "_cmd_notify_unsubscribe"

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
            _kbn_stub.remove_notify_sub = lambda conn, task_id=None, platform=None, chat_id=None, thread_id=None: True
            _nt_stub = types.ModuleType("hermes_cli.kanban_notify_thread")
            _nt_stub.resolve_unsubscribe_thread = lambda conn, args: None
            _saved_nt = sys.modules.get("hermes_cli.kanban_notify_thread")
            sys.modules["hermes_cli.kanban_notify_thread"] = _nt_stub
            args = types.SimpleNamespace(task_id="t1", platform="telegram", chat_id="c1")
            return str(self._fn(args))
        finally:
            for _k, _v in _saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)
            for _k, _v in _extra_saved.items():
                setattr(mod, _k, _v)
            pass


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
