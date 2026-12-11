'''twin for batch386:get_all_tool_names.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/memory_manager.py'
    PY_FN = 'get_all_tool_names'
    C_FN = 'cc386_get_all_names_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _self = mod.MemoryManager.__new__(mod.MemoryManager)
        _self._tool_to_provider = dict(fx.get('tool_map') or {})
        return _j.dumps(sorted(_self.get_all_tool_names()))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
