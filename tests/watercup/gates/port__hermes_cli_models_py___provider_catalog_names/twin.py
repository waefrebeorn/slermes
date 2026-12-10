'''twin for batch320:_provider_catalog_names.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/models.py'
    PY_FN = '_provider_catalog_names'
    C_FN = 'cc320_provider_catalog_names_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o1 = getattr(mod, 'static_catalog', None)
        _o2 = getattr(mod, '_PROVIDER_RETIRED_ALIASES', None)
        if _o1 is not None:
            mod.static_catalog = lambda p: _copy.deepcopy(fx.get('catalog') or [])
        if _o2 is not None:
            mod._PROVIDER_RETIRED_ALIASES = {fx.get('provider') or '': tuple(fx.get('retired') or [])}
        try:
            return str(mod._provider_catalog_names(fx.get('provider') or ''))
        finally:
            if _o1 is not None:
                mod.static_catalog = _o1
            if _o2 is not None:
                mod._PROVIDER_RETIRED_ALIASES = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
