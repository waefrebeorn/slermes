'''twin for batch113:_default_model_override.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/models_dev.py'
    PY_FN = '_default_model_override'
    C_FN = 'cc113_default_override_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        _o1 = mod._provider_override_section
        _o2 = mod._alias_override_section
        mod._provider_override_section = lambda provider, config=None: _copy.deepcopy(fx.get('canon_section'))
        mod._alias_override_section = lambda override_provider=None, config=None: _copy.deepcopy(fx.get('alias_section'))
        _o3 = mod._load_model_overrides
        mod._load_model_overrides = lambda config=None: _copy.deepcopy(fx.get('overrides') or {})
        try:
            _r = mod._default_model_override('p', override_provider='a')
            return _j.dumps(_r, sort_keys=True) if _r is not None else 'None'
        finally:
            mod._load_model_overrides = _o3
            mod._alias_override_section = _o2
            mod._provider_override_section = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
