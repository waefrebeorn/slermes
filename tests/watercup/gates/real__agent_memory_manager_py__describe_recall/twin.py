'''twin for batch127:describe_recall.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/memory_manager.py'
    PY_FN = 'describe_recall'
    C_FN = 'cc127_describe_recall_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _cls = None
        for _c in vars(mod).values():
            if isinstance(_c, type) and hasattr(_c, 'describe_recall'):
                _cls = _c
                break
        obj = object.__new__(_cls)
        import types as _types
        obj._each_provider = lambda label, fn: [_types.SimpleNamespace(**s) for s in (fx.get('statuses') or [])]
        return obj.describe_recall()

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
