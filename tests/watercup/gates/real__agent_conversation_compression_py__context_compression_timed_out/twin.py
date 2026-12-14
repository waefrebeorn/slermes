'''twin for batch160:context_compression_timed_out.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = 'context_compression_timed_out'
    C_FN = 'cc160_timed_out_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import threading as _threading
        if not fx.get('vars_ok'):
            class _Slotted:
                # slots must LIST the attribute the fixture sets: __slots__=() makes
                # object.__setattr__ raise AttributeError, which reads as a port divergence
                __slots__ = ('_last_compression_timed_out',)
            _agent = _Slotted()
            object.__setattr__(_agent, '_last_compression_timed_out', fx.get('attr'))
        else:
            _agent = _types.SimpleNamespace(_last_compression_timed_out=fx.get('attr'))
            if fx.get('state_present'):
                if fx.get('state_is_local'):
                    _st = _threading.local()
                    _st.timed_out = fx.get('state_timed_out')
                else:
                    _st = object()
                _agent._context_compression_timeout_state = _st
        _r = mod.context_compression_timed_out(_agent)
        return str(_r)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
