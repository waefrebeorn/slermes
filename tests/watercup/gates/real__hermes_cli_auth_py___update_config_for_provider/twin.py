"""twin for hermes_cli/auth.py:_update_config_for_provider."""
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
    PY_FN = "_update_config_for_provider"
    C_FN = "_update_config_for_provider"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import contextlib as _cl, tempfile as _tf
        td = Path(_tf.mkdtemp())
        @_cl.contextmanager
        def _fake_lock(*a, **kw):
            yield
        saved_store = []
        cfg_stub = types.ModuleType("hermes_cli.config")
        cfg_stub.clear_model_endpoint_credentials = lambda cfg: None
        cfg_stub.read_raw_config = lambda: {}
        cfg_stub.save_config = lambda c: None
        cfg_stub._is_secret_config_key = lambda k: False
        cfg_stub.require_readable_config_before_write = lambda p: None
        saved_cfgmod = sys.modules.get("hermes_cli.config")
        saved_al = getattr(mod, "_auth_store_lock", None)
        saved_load = getattr(mod, "_load_auth_store", None)
        saved_save = getattr(mod, "_save_auth_store", None)
        saved_path = getattr(mod, "get_config_path", None)
        saved_req = getattr(mod, "require_readable_config_before_write", None)
        try:
            sys.modules["hermes_cli.config"] = cfg_stub
            if saved_al is not None:
                mod._auth_store_lock = _fake_lock
            if saved_load is not None:
                mod._load_auth_store = lambda: {}
            if saved_save is not None:
                mod._save_auth_store = lambda s: saved_store.append(dict(s))
            if saved_path is not None:
                mod.get_config_path = lambda: td / "config.yaml"
            if saved_req is not None:
                mod.require_readable_config_before_write = lambda p: None
            self._fn(fx.get("provider_id") or "nous", fx.get("inference_base_url") or "https://api.example")
            return str(saved_store[0].get("active_provider")) if saved_store else "unsaved"
        finally:
            if saved_cfgmod is None:
                sys.modules.pop("hermes_cli.config", None)
            else:
                sys.modules["hermes_cli.config"] = saved_cfgmod
            if saved_al is not None:
                mod._auth_store_lock = saved_al
            if saved_load is not None:
                mod._load_auth_store = saved_load
            if saved_save is not None:
                mod._save_auth_store = saved_save
            if saved_path is not None:
                mod.get_config_path = saved_path
            if saved_req is not None:
                mod.require_readable_config_before_write = saved_req

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
