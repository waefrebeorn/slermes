'''twin for batch377:_global_auth_file_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth.py'
    PY_FN = '_global_auth_file_path'
    C_FN = 'cc377_global_auth_path_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from pathlib import Path as _Path
        import hermes_constants as _hc
        _o1 = getattr(_hc, 'get_default_hermes_root', None)
        _o2 = getattr(mod, 'get_hermes_home', None)
        _o3 = getattr(mod, '_same_path', None)
        if _o1 is not None:
            def _root_fn():
                if fx.get('root_raises'):
                    raise RuntimeError('x')
                return _Path(fx.get('root') or '')
            _hc.get_default_hermes_root = _root_fn
        if _o2 is not None:
            mod.get_hermes_home = lambda: _Path(fx.get('home') or '')
        if _o3 is not None:
            mod._same_path = lambda a, b: bool(fx.get('same'))
        try:
            _r = mod._global_auth_file_path()
            return str(_r) if _r is not None else 'None'
        finally:
            if _o1 is not None:
                _hc.get_default_hermes_root = _o1
            if _o2 is not None:
                mod.get_hermes_home = _o2
            if _o3 is not None:
                mod._same_path = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
