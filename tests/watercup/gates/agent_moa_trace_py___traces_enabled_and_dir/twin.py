"""twin for agent/moa_trace.py:_traces_enabled_and_dir (load_config patched)."""
import os as _os

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/moa_trace.py"
    PY_FN = "_traces_enabled_and_dir"
    C_FN = "mt_traces_dir_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import types as _t
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.moa_trace")
        import importlib as _il
        cfgmod = _il.import_module("hermes_cli.config")
        home_saved = _os.environ.get("USERPROFILE")
        env_saved = {}
        for k in (fx.get("env") or {}):
            env_saved[k] = _os.environ.get(k)
        if fx.get("home") is not None:
            _os.environ["USERPROFILE"] = fx["home"]
        for k, v in (fx.get("env") or {}).items():
            _os.environ[k] = v
        old_load = getattr(cfgmod, "load_config", None) if cfgmod else None
        old_home = getattr(mod, "get_hermes_home", None) if hasattr(mod, "get_hermes_home") else None
        from pathlib import Path as _P
        if fx.get("load_fails"):
            def _boom():
                raise RuntimeError("no config")
            if cfgmod is not None:
                cfgmod.load_config = _boom
        elif cfgmod is not None:
            cfgmod.load_config = lambda: fx.get("config")
        if old_home is not None:
            mod.get_hermes_home = lambda: _P(fx.get("home") or "")
        try:
            r = mod._traces_enabled_and_dir()
            return "null" if r is None else str(r).replace("\\", "/")
        finally:
            if cfgmod is not None and old_load is not None:
                cfgmod.load_config = old_load
            if old_home is not None:
                mod.get_hermes_home = old_home
            if home_saved is None:
                _os.environ.pop("USERPROFILE", None)
            else:
                _os.environ["USERPROFILE"] = home_saved
            for k, v in env_saved.items():
                if v is None:
                    _os.environ.pop(k, None)
                else:
                    _os.environ[k] = v

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
