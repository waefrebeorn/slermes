'''twin for batch127:has_tool.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/memory_manager.py'
    PY_FN = 'has_tool'
    C_FN = 'cc127_has_tool_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _cls = None
        for _c in vars(mod).values():
            if isinstance(_c, type) and hasattr(_c, 'has_tool'):
                _cls = _c
                break
        obj = object.__new__(_cls)
        obj._tool_to_provider = {k: object() for k in (fx.get('tool_keys') or [])}
        return str(obj.has_tool(fx.get('tool_name') or ''))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
