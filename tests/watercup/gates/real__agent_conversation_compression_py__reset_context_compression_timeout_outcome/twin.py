'''twin for batch163:reset_context_compression_timeout_outcome.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = 'reset_context_compression_timeout_outcome'
    C_FN = 'cc163_mark_timeout_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _o1 = mod._set_context_compression_timeout_outcome
        _cap = []
        mod._set_context_compression_timeout_outcome = lambda agent, timed_out: _cap.append(timed_out)
        try:
            mod.reset_context_compression_timeout_outcome(_types.SimpleNamespace())
            return f"set|{_cap[0] if _cap else None}"
        finally:
            mod._set_context_compression_timeout_outcome = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
