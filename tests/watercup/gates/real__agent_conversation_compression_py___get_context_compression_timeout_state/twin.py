'''twin for batch153:_get_context_compression_timeout_state.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = '_get_context_compression_timeout_state'
    C_FN = 'cc153_timeout_state_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import threading as _threading
        if not fx.get('vars_ok'):
            class _Slotted:
                __slots__ = ()
            _agent = _Slotted()
        else:
            _agent = _types.SimpleNamespace()
            if fx.get('has_lock'):
                _agent._context_compression_timeout_state_lock = _threading.Lock()
            _kind = fx.get('state_kind')
            if _kind == 'local':
                _agent._context_compression_timeout_state = _threading.local()
            elif _kind == 'other':
                _agent._context_compression_timeout_state = object()
        _r = mod._get_context_compression_timeout_state(_agent, create=bool(fx.get('create')))
        if _r is None:
            return 'None'
        _lock, _state = _r
        _lock_tok = 'lock' if fx.get('has_lock') else 'newlock'
        _state_tok = 'local' if isinstance(_state, _threading.local) else 'None'
        return f"{_lock_tok}|{_state_tok}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
