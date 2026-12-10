'''twin for batch113:_override_for.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/models_dev.py'
    PY_FN = '_override_for'
    C_FN = 'cc113_override_for_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        _o1 = mod._explicit_model_override
        _o2 = mod._default_model_override
        mod._explicit_model_override = lambda provider, model, config=None, override_provider=None: _copy.deepcopy(fx.get('explicit'))
        mod._default_model_override = lambda provider, config=None, override_provider=None: _copy.deepcopy(fx.get('default'))
        try:
            _r = mod._override_for('p', 'm', catalog_hit=bool(fx.get('catalog_hit')), override_provider='a')
            return _j.dumps(_r, sort_keys=True) if _r is not None else 'None'
        finally:
            mod._explicit_model_override = _o1
            mod._default_model_override = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
