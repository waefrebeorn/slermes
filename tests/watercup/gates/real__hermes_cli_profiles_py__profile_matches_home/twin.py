'''twin for batch405:profile_matches_home.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/profiles.py'
    PY_FN = 'profile_matches_home'
    C_FN = 'cc405_profile_matches_home_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from pathlib import Path as _RealPath
        class _FakePath:
            def __init__(self, p=''):
                self._p = str(p)
            def expanduser(self):
                return self
            def resolve(self, strict=False):
                if self._p == (fx.get('target') or ''):
                    return _RealPath(fx.get('resolved_target') or '')
                return _RealPath(fx.get('resolved_home') or '')
            def __str__(self):
                return self._p
        _name = fx.get('name') or ''
        _home = fx.get('home')
        _o1 = getattr(mod, 'get_profile_dir', None)
        _o2 = getattr(mod, 'Path', None)
        if _o1 is not None:
            def _gpd(name):
                if fx.get('target_raises'):
                    raise RuntimeError('x')
                return fx.get('target') or ''
            mod.get_profile_dir = _gpd
        if _o2 is not None:
            mod.Path = _FakePath
        import hermes_constants as _hc
        _o3 = getattr(_hc, 'get_hermes_home', None)
        if _o3 is not None:
            _hc.get_hermes_home = lambda: fx.get('home') or ''
        try:
            return str(mod.profile_matches_home(_name, _RealPath(_home) if _home is not None else _FakePath(fx.get('resolved_home') or '')))
        finally:
            if _o1 is not None:
                mod.get_profile_dir = _o1
            if _o2 is not None:
                mod.Path = _o2
            if _o3 is not None:
                _hc.get_hermes_home = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
