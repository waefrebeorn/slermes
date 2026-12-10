'''twin for batch161:compression_attempt_stalled.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = 'compression_attempt_stalled'
    C_FN = 'cc161_attempt_stalled_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import time as _time
        _o1 = mod.resolve_context_compression_timeouts
        mod.resolve_context_compression_timeouts = lambda: (fx.get('idle_default'), None)
        _o_m = _time.monotonic
        _time.monotonic = lambda: fx.get('monotonic') or 0
        def _secs():
            if fx.get('fence_raises'):
                raise RuntimeError('boom')
            return fx.get('fence_seconds')
        _fence = _types.SimpleNamespace(seconds_since_progress=_secs) if fx.get('fence_present') else None
        try:
            _r = mod.compression_attempt_stalled(commit_fence=_fence, started_at=fx.get('started_at'),
                                                 idle_timeout_seconds=fx.get('idle'))
            return str(_r)
        finally:
            mod.resolve_context_compression_timeouts = _o1
            _time.monotonic = _o_m

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
