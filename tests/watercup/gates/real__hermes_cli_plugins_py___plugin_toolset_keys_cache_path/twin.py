'''twin for batch307:_plugin_toolset_keys_cache_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/plugins.py'
    PY_FN = '_plugin_toolset_keys_cache_path'
    C_FN = 'cc307_toolset_keys_path_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl
        _o1 = getattr(mod, 'get_hermes_home', None)
        if _o1 is not None:
            mod.get_hermes_home = lambda: _pl.Path(fx.get('home') or '')
        try:
            return str(mod._plugin_toolset_keys_cache_path())
        finally:
            if _o1 is not None:
                mod.get_hermes_home = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
