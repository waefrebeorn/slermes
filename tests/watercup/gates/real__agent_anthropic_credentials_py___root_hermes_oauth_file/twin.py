'''twin for batch208:_root_hermes_oauth_file.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/anthropic_credentials.py'
    PY_FN = '_root_hermes_oauth_file'
    C_FN = 'cc208_root_oauth_file_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl, tempfile
        import hermes_constants as _hc
        _base = _pl.Path(tempfile.mkdtemp())
        _root = _base / 'root-home'
        _home = _base / 'root-home' if fx.get('same') else _base / 'profile-home'
        _root.mkdir(parents=True, exist_ok=True)
        _home.mkdir(parents=True, exist_ok=True)
        _o1 = _hc.get_default_hermes_root
        _o2 = _hc.get_hermes_home
        def _root_fn():
            if fx.get('raises'):
                raise RuntimeError('boom')
            return _root
        _hc.get_default_hermes_root = _root_fn
        _hc.get_hermes_home = lambda: _home
        _o3 = getattr(mod, 'get_hermes_home', None)
        mod.get_hermes_home = lambda: _home
        try:
            _r = mod._root_hermes_oauth_file()
            return 'None' if _r is None else f'FILE:{_r.name}'
        finally:
            _hc.get_default_hermes_root = _o1
            _hc.get_hermes_home = _o2
            if _o3 is not None:
                mod.get_hermes_home = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
