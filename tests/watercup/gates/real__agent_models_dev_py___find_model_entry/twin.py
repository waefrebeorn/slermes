'''twin for batch111:_find_model_entry.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/models_dev.py'
    PY_FN = '_find_model_entry'
    C_FN = 'cc111_find_model_entry_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        _oa = mod._catalog_lookup_aliases
        mod._catalog_lookup_aliases = lambda provider, model: list(fx.get('aliases') or [])
        try:
            _r = mod._find_model_entry(_copy.deepcopy(fx.get('models') or {}), fx.get('model') or '', fx.get('provider') or '')
            return _j.dumps(_r, sort_keys=True) if _r is not None else 'None'
        finally:
            mod._catalog_lookup_aliases = _oa

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
