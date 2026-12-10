'''twin for batch318:_reverse_alias_for_display.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'cli.py'
    PY_FN = '_reverse_alias_for_display'
    C_FN = 'cc318_reverse_alias_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, copy as _copy
        _fake = _types.ModuleType('hermes_cli.config')
        _fake.load_config = lambda: _copy.deepcopy(fx.get('cfg'))
        _saved_mod = _sys.modules.get('hermes_cli.config')
        _sys.modules['hermes_cli.config'] = _fake
        _saved_cache = getattr(mod, '_REVERSE_ALIAS_CACHE', None)
        if fx.get('cache_none'):
            mod._REVERSE_ALIAS_CACHE = None
        else:
            mod._REVERSE_ALIAS_CACHE = dict(fx.get('cache') or {})
        try:
            return mod._reverse_alias_for_display(fx.get('model_name') or '')
        finally:
            if _saved_mod is None:
                _sys.modules.pop('hermes_cli.config', None)
            else:
                _sys.modules['hermes_cli.config'] = _saved_mod
            mod._REVERSE_ALIAS_CACHE = _saved_cache

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
