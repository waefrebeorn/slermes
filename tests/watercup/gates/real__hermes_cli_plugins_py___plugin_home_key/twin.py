'''twin for batch307:_plugin_home_key.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/plugins.py'
    PY_FN = '_plugin_home_key'
    C_FN = 'cc307_plugin_home_key_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl
        _o1 = getattr(mod, 'get_hermes_home', None)
        _o2 = getattr(mod, 'hermes_home_key', None)
        if _o1 is not None:
            mod.get_hermes_home = lambda: _pl.Path(fx.get('home') or '')
        if _o2 is not None:
            mod.hermes_home_key = lambda p=None: fx.get('key') or ''
        try:
            _r = mod._plugin_home_key()
            return f"{_r}|{mod.get_hermes_home().absolute()}"
        finally:
            if _o1 is not None:
                mod.get_hermes_home = _o1
            if _o2 is not None:
                mod.hermes_home_key = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
