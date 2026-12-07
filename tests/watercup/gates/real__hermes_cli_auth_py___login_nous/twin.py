"""twin for hermes_cli/auth.py:_login_nous."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth.py"
    PY_FN = "_login_nous"
    C_FN = "_login_nous"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = None
        for _n in (n for n in sys.modules if "auth_nous" in n):
            mod = sys.modules[_n]
            break
        if mod is None:
            import hermes_cli.auth_nous as mod
        calls = []
        import contextlib as _cl
        @_cl.contextmanager
        def _fake_lock(*a, **kw):
            yield
        _state = {"inference_base_url": "https://i.example"}
        _saved = {}
        def _prime(_m, _name, _val):
            _old = getattr(_m, _name, None)
            if _old is not None:
                _saved.setdefault(id(_m), {})[_name] = _old
                setattr(_m, _name, _val)
        _prime(mod, "_offer_shared_nous_import", lambda timeout=15.0: dict(_state))
        _prime(mod, "_pick_nous_model_after_login", lambda *a, **kw: None)
        if hasattr(mod, "drain"):
            _prime(mod, "drain", lambda: [])
        import hermes_cli.auth as _authmod
        _prime(_authmod, "_auth_store_lock", _fake_lock)
        _prime(_authmod, "_load_auth_store", lambda: {})
        _prime(_authmod, "_save_active_provider_state", lambda pid, st: calls.append(pid) or "saved")
        _prime(_authmod, "_write_shared_nous_state", lambda *a, **kw: None)
        _prime(_authmod, "_sync_nous_pool_from_auth_store", lambda *a, **kw: None)
        _prime(_authmod, "_update_config_for_provider", lambda *a, **kw: None)
        _prime(_authmod, "_save_model_choice", lambda *a, **kw: None)
        _anon_stub = types.ModuleType("hermes_cli.anon_auth")
        _anon_stub.settle_after_upgrade = lambda *a, **kw: None
        _saved_anon = sys.modules.get("hermes_cli.anon_auth")
        sys.modules["hermes_cli.anon_auth"] = _anon_stub
        _args = types.SimpleNamespace(timeout=1.0)
        _pconfig = types.SimpleNamespace(client_id="cid")
        try:
            mod._login_nous(_args, _pconfig)
            return "called" if calls else "silent"
        finally:
            if _saved_anon is None:
                sys.modules.pop("hermes_cli.anon_auth", None)
            else:
                sys.modules["hermes_cli.anon_auth"] = _saved_anon
            for _mid, _attrs in _saved.items():
                _mobj = mod if _mid == id(mod) else _authmod
                for _k, _v in _attrs.items():
                    setattr(_mobj, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
