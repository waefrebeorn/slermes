'''twin for batch101:_apply_threshold_tokens_cap.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_apply_threshold_tokens_cap'
    C_FN = 'cc101_apply_threshold_cap_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _cls = None
        for _c in vars(mod).values():
            if isinstance(_c, type) and hasattr(_c, '_apply_threshold_tokens_cap'):
                _cls = _c
                break
        obj = object.__new__(_cls)
        obj.context_length = fx.get('context_length')
        obj.threshold_tokens = fx.get('threshold_tokens')
        obj._aux_context_ceiling = fx.get('aux_ceiling')
        obj._effective_threshold_cap = lambda ctx=None: fx.get('cap')
        obj._apply_threshold_tokens_cap()
        return str(obj.threshold_tokens)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
