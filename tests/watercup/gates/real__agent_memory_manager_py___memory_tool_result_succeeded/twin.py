'''twin for batch126:_memory_tool_result_succeeded.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/memory_manager.py'
    PY_FN = '_memory_tool_result_succeeded'
    C_FN = 'cc126_memory_result_succeeded_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _cls = None
        for _c in vars(mod).values():
            if isinstance(_c, type) and hasattr(_c, '_memory_tool_result_succeeded'):
                _cls = _c
                break
        obj = object.__new__(_cls)
        return str(obj._memory_tool_result_succeeded(_copy.deepcopy(fx.get('result'))))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
