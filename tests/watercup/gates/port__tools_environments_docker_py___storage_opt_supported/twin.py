'''twin for tools/environments/docker.py:_storage_opt_supported.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/environments/docker.py'
    PY_FN = '_storage_opt_supported'
    C_FN = 'dk48_storage_opt_supported_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        import types as _types
        _cls = None
        for _v in vars(mod).values():
            if isinstance(_v, type) and hasattr(_v, "_storage_opt_supported"):
                _cls = _v
                break
        _fn = _cls._storage_opt_supported.__func__ if hasattr(_cls._storage_opt_supported, "__func__") else _cls._storage_opt_supported
        _g = _fn.__globals__
        _saved = {}
        for _k in ("_storage_opt_ok", "find_docker", "run_capture"):
            _saved[_k] = _g.get(_k)
        _g["_storage_opt_ok"] = fx.get("cached")
        _g["find_docker"] = lambda: "docker"
        def _rc(args, **kw):
            if fx.get("raises"):
                raise RuntimeError("run boom")
            if "info" in args:
                return _types.SimpleNamespace(returncode=fx.get("driver_rc", 0), stdout=fx.get("driver_out") or "", stderr="")
            return _types.SimpleNamespace(returncode=fx.get("probe_rc", 0), stdout=fx.get("probe_out") or "", stderr=fx.get("probe_err") or "")
        _g["run_capture"] = _rc
        _osub = mod.subprocess.run
        mod.subprocess.run = lambda *a, **k: None
        try:
            r = _cls._storage_opt_supported()
        finally:
            mod.subprocess.run = _osub
            for _k, _v in _saved.items():
                if _k in _g:
                    _g[_k] = _v
        return "true" if r else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
