'''twin for batch114:_override_context_window.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/models_dev.py'
    PY_FN = '_override_context_window'
    C_FN = 'cc114_override_context_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o1 = mod._explicit_model_override
        mod._explicit_model_override = lambda provider, model, config=None, override_provider=None: _copy.deepcopy(fx.get('explicit'))
        try:
            return str(mod._override_context_window('p', 'm'))
        finally:
            mod._explicit_model_override = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
