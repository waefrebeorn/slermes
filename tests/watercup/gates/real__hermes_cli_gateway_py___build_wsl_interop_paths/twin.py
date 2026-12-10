'''twin for batch363:_build_wsl_interop_paths.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway.py'
    PY_FN = '_build_wsl_interop_paths'
    C_FN = 'cc363_wsl_paths_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import shutil as _shutil, json as _j
        from pathlib import Path as _Path
        _o1 = getattr(mod, 'is_wsl', None)
        _o2 = getattr(_shutil, 'which', None)
        _o3 = getattr(_Path, 'exists', None)
        if _o1 is not None:
            mod.is_wsl = lambda: bool(fx.get('is_wsl'))
        if _o2 is not None:
            _shutil.which = lambda exe, path=None: (fx.get('which') or {}).get(exe)
        if _o3 is not None:
            _existing = set(fx.get('existing') or [])
            _Path.exists = lambda self_: str(self_) in _existing
        try:
            _r = mod._build_wsl_interop_paths(list(fx.get('path_entries') or []))
            return _j.dumps([str(x) for x in _r], sort_keys=True)
        finally:
            if _o1 is not None:
                mod.is_wsl = _o1
            if _o2 is not None:
                _shutil.which = _o2
            if _o3 is not None:
                _Path.exists = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
