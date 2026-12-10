'''twin for batch108:_find_turn_pair_end.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_find_turn_pair_end'
    C_FN = 'cc108_find_turn_pair_end_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _cls = None
        for _c in vars(mod).values():
            if isinstance(_c, type) and hasattr(_c, '_find_turn_pair_end'):
                _cls = _c
                break
        obj = object.__new__(_cls)
        import copy as _copy
        return str(obj._find_turn_pair_end(_copy.deepcopy(fx.get('messages') or []), fx.get('user_idx')))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
