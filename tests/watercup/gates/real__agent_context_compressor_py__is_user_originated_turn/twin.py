'''twin for batch344:is_user_originated_turn.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = 'is_user_originated_turn'
    C_FN = 'cc344_is_user_origin_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o1 = getattr(mod, 'user_originated_turn_view', None)
        if _o1 is not None:
            mod.user_originated_turn_view = lambda message: fx.get('view')
        try:
            return str(mod.is_user_originated_turn(_copy.deepcopy(fx.get('view'))))
        finally:
            if _o1 is not None:
                mod.user_originated_turn_view = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
