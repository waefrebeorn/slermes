'''twin for batch249:_runtime_dir_is_ours.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway.py'
    PY_FN = '_runtime_dir_is_ours'
    C_FN = 'cc249_runtime_ours_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import os as _os, pathlib as _pl
        _d = _pl.Path(fx.get('dir_str') or '')
        if fx.get('exists'):
            _d.mkdir(parents=True, exist_ok=True)
        elif _d.exists():
            _d.rmdir()
        _o1 = getattr(_os, 'getuid', None)
        _os.getuid = lambda: int(fx.get('uid') or 0)
        try:
            return str(mod._runtime_dir_is_ours(str(_d)))
        finally:
            if _o1 is None:
                try:
                    del _os.getuid
                except Exception:
                    pass
            else:
                _os.getuid = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
