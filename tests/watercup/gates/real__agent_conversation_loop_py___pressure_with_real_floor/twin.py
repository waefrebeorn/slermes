'''twin for batch141:_pressure_with_real_floor.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_pressure_with_real_floor'
    C_FN = 'cc141_pressure_floor_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import types as _types
        _comp = _types.SimpleNamespace(last_real_prompt_tokens=fx.get('last_real'), awaiting_real_usage_after_compression=bool(fx.get('awaiting')))
        return str(self._mod._pressure_with_real_floor(_comp, fx.get('rough') or 0))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
