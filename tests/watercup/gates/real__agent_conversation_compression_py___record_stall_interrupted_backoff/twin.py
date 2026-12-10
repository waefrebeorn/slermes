'''twin for batch151:_record_stall_interrupted_backoff.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = '_record_stall_interrupted_backoff'
    C_FN = 'cc151_stall_backoff_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _o1 = mod.compression_attempt_stalled
        _o2 = mod._stall_source_fingerprint
        mod.compression_attempt_stalled = lambda **kw: bool(fx.get('stalled'))
        mod._stall_source_fingerprint = lambda agent, messages, approx: fx.get('fingerprint') or ''
        _cap = []
        def _record(error, failure_kind=None):
            _cap.append(error)
            if fx.get('record_raises'):
                raise RuntimeError('boom')
        if fx.get('has_record'):
            _comp = _types.SimpleNamespace(record_timeout_failure=_record)
        else:
            _comp = _types.SimpleNamespace()
        _agent = _types.SimpleNamespace(context_compressor=_comp, session_id='s1')
        try:
            _r = mod._record_stall_interrupted_backoff(_agent, commit_fence=None, started_at=0.0,
                                                       messages=[], approx_tokens=None)
            return f"{_r}|{_cap[0] if _cap else ''}"
        finally:
            mod.compression_attempt_stalled = _o1
            mod._stall_source_fingerprint = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
