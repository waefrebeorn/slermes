'''twin for batch102:_is_real_user_message.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = '_is_real_user_message'
    C_FN = 'cc102_is_real_user_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import agent.context_compressor as _cx
        _o1 = mod.is_user_role_scaffolding
        _o2 = _cx.ContextCompressor._is_synthetic_compression_user_turn
        mod.is_user_role_scaffolding = lambda m: bool(fx.get('scaffolding'))
        _cx.ContextCompressor._is_synthetic_compression_user_turn = classmethod(lambda cls, m: bool(fx.get('synthetic')))
        try:
            return str(mod._is_real_user_message(_copy.deepcopy(fx.get('message'))))
        finally:
            mod.is_user_role_scaffolding = _o1
            _cx.ContextCompressor._is_synthetic_compression_user_turn = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
