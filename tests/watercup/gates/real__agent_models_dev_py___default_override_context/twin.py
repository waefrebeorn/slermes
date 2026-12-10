'''twin for batch114:_default_override_context.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/models_dev.py'
    PY_FN = '_default_override_context'
    C_FN = 'cc114_default_override_context_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o1 = mod._default_model_override
        mod._default_model_override = lambda provider, config=None, override_provider=None: _copy.deepcopy(fx.get('default'))
        try:
            return str(mod._default_override_context('p'))
        finally:
            mod._default_model_override = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
