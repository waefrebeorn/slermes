'''twin for batch123:managed_execution_enabled.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_runtime.py'
    PY_FN = 'managed_execution_enabled'
    C_FN = 'cc123_managed_execution_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import threading as _th
        _cls = None
        for _c in vars(mod).values():
            if isinstance(_c, type) and hasattr(_c, 'managed_execution_enabled'):
                _cls = _c
                break
        obj = object.__new__(_cls)
        obj._execution_consumers_lock = _th.Lock()
        obj._execution_consumers = {'a'} if fx.get('consumers_present') else set()
        return str(obj.managed_execution_enabled())

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
