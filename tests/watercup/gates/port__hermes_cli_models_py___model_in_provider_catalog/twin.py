'''twin for batch321:_model_in_provider_catalog.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/models.py'
    PY_FN = '_model_in_provider_catalog'
    C_FN = 'cc321_model_in_catalog_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o1 = getattr(mod, '_provider_catalog_names', None)
        if _o1 is not None:
            mod._provider_catalog_names = lambda p: tuple((fx.get('catalogs') or {}).get(p) or [])
        try:
            return str(mod._model_in_provider_catalog(fx.get('name_lower') or '', set(fx.get('providers') or [])))
        finally:
            if _o1 is not None:
                mod._provider_catalog_names = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
