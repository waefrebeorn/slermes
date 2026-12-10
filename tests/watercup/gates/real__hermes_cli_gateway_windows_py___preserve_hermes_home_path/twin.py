'''twin for batch326:_preserve_hermes_home_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway_windows.py'
    PY_FN = '_preserve_hermes_home_path'
    C_FN = 'cc326_preserve_path_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types
        _fake = _types.ModuleType('hermes_cli.config')
        _fake.get_hermes_home = lambda: fx.get('home') or ''
        _saved = _sys.modules.get('hermes_cli.config')
        _sys.modules['hermes_cli.config'] = _fake
        _o1 = getattr(mod, '_hermes_home', None)
        if _o1 is not None:
            import pathlib as _pl
            mod._hermes_home = lambda: _pl.Path(fx.get('home') or '')
        try:
            return mod._preserve_hermes_home_path(fx.get('path') or '')
        finally:
            if _saved is None:
                _sys.modules.pop('hermes_cli.config', None)
            else:
                _sys.modules['hermes_cli.config'] = _saved
            if _o1 is not None:
                mod._hermes_home = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
