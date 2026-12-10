'''twin for batch106:_ensure_last_n_user_messages_in_tail.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_ensure_last_n_user_messages_in_tail'
    C_FN = 'cc106_ensure_n_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _cls = None
        for _c in vars(mod).values():
            if isinstance(_c, type) and hasattr(_c, '_ensure_last_n_user_messages_in_tail'):
                _cls = _c
                break
        obj = object.__new__(_cls)
        obj.quiet_mode = True
        obj._find_last_user_message_idx = lambda msgs, he: fx.get('last_user_idx')
        obj._find_turn_pair_end = lambda msgs, idx: fx.get('pair_end')
        obj._real_user_indices_desc = lambda msgs, he: list(fx.get('real_desc') or [])
        return str(obj._ensure_last_n_user_messages_in_tail([], fx.get('cut_idx'), fx.get('head_end'), fx.get('n')))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
