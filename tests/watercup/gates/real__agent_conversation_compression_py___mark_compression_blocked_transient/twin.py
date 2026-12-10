'''twin for batch153:_mark_compression_blocked_transient.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = '_mark_compression_blocked_transient'
    C_FN = 'cc153_mark_transient_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        if fx.get('frozen_agent'):
            class _Frozen:
                __slots__ = ()
                _compression_blocked_transient = 'OLD'
                session_id = 's1'
            _agent = _Frozen()
        else:
            _agent = _types.SimpleNamespace(_compression_blocked_transient='OLD', session_id='s1')
        _comp = _types.SimpleNamespace(_last_summary_error='err-x')
        mod._mark_compression_blocked_transient(_agent, _comp, fx.get('reason'))
        return str(getattr(_agent, '_compression_blocked_transient', None))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
