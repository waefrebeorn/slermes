'''twin for batch386:get_provider.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/memory_manager.py'
    PY_FN = 'get_provider'
    C_FN = 'cc386_get_provider_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _self = mod.MemoryManager.__new__(mod.MemoryManager)
        _self._providers = [_types.SimpleNamespace(name=p.get('name')) for p in (fx.get('providers') or [])]
        _r = _self.get_provider(fx.get('name') or '')
        return _r.name if _r is not None else 'None'

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
