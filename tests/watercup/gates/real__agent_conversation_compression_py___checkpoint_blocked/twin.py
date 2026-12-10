'''twin for batch152:_checkpoint_blocked.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression_checkpoint.py'
    PY_FN = '_checkpoint_blocked'
    C_FN = 'cc152_checkpoint_blocked_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _e = mod._checkpoint_blocked(fx.get('reason'))
        return f"{type(_e).__name__}|{_e}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
