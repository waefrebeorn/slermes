'''twin for batch108:_align_boundary_backward.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_align_boundary_backward'
    C_FN = 'cc108_align_backward_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _cls = None
        for _c in vars(mod).values():
            if isinstance(_c, type) and hasattr(_c, '_align_boundary_backward'):
                _cls = _c
                break
        obj = object.__new__(_cls)
        import copy as _copy
        return str(obj._align_boundary_backward(_copy.deepcopy(fx.get('messages') or []), fx.get('idx')))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
