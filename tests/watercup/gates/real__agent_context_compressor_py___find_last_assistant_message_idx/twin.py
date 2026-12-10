'''twin for batch107:_find_last_assistant_message_idx.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_find_last_assistant_message_idx'
    C_FN = 'cc107_find_last_assistant_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _cls = None
        for _c in vars(mod).values():
            if isinstance(_c, type) and hasattr(_c, '_find_last_assistant_message_idx'):
                _cls = _c
                break
        obj = object.__new__(_cls)
        import copy as _copy
        obj._is_context_summary_message = lambda m: bool(m.get('_summary')) if isinstance(m, dict) else False
        return str(obj._find_last_assistant_message_idx(_copy.deepcopy(fx.get('messages') or []), fx.get('head_end')))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
