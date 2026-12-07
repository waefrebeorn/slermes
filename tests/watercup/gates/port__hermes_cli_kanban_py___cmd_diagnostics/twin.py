"""twin for hermes_cli/kanban.py:_cmd_diagnostics."""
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
    PY_FN = "_cmd_diagnostics"
    C_FN = "_cmd_diagnostics"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import contextlib as _cl
        @_cl.contextmanager
        def _fake_close(*a, **kw):
            yield types.SimpleNamespace(execute=lambda *a, **kw: types.SimpleNamespace(fetchall=lambda: [], fetchone=lambda: None))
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
            _diag_stub = types.ModuleType("hermes_cli.kanban_diagnostics")
            _diag_stub.config_from_runtime_config = lambda cfg: {}
            _diag_stub.collect_diagnostics = lambda conn, cfg=None: fx.get("diags") or []
            _saved_diag = sys.modules.get("hermes_cli.kanban_diagnostics")
            sys.modules["hermes_cli.kanban_diagnostics"] = _diag_stub
            _cfg_stub = types.ModuleType("hermes_cli.config")
            _cfg_stub.load_config = lambda: {}
            _saved_cfgm = sys.modules.get("hermes_cli.config")
            sys.modules["hermes_cli.config"] = _cfg_stub
            r = self._fn(types.SimpleNamespace())
            return str(r)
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
