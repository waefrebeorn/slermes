'''twin for batch106:_ensure_last_assistant_message_in_tail.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_ensure_last_assistant_message_in_tail'
    C_FN = 'cc106_ensure_assistant_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _cls = None
        for _c in vars(mod).values():
            if isinstance(_c, type) and hasattr(_c, '_ensure_last_assistant_message_in_tail'):
                _cls = _c
                break
        obj = object.__new__(_cls)
        obj.quiet_mode = True
        obj._find_last_assistant_message_idx = lambda msgs, he: fx.get('last_asst_idx')
        obj._align_boundary_backward = lambda msgs, idx: fx.get('aligned')
        return str(obj._ensure_last_assistant_message_in_tail([], fx.get('cut_idx'), fx.get('head_end')))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
