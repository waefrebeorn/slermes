'''twin for batch343:user_originated_turn_view.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = 'user_originated_turn_view'
    C_FN = 'cc343_user_origin_view_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _o1 = getattr(mod, 'split_user_originated_turn', None)
        if _o1 is not None:
            mod.split_user_originated_turn = lambda message: (None, fx.get('view'))
        try:
            _r = mod.user_originated_turn_view(_copy.deepcopy(fx.get('message')))
            return _j.dumps(_r, sort_keys=True) if _r is not None else 'None'
        finally:
            if _o1 is not None:
                mod.split_user_originated_turn = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
