'''twin for batch357:record_timeout_failure.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = 'record_timeout_failure'
    C_FN = 'cc357_record_timeout_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import agent.conversation_compression as _cc
        _captured = {}
        _o1 = getattr(mod, '_next_timeout_cooldown', None)
        _o2 = getattr(_cc, 'resolve_context_compression_timeouts', None)
        if _o1 is not None:
            mod._next_timeout_cooldown = lambda self_: float(fx.get('ladder_secs') or 0)
        if _o2 is not None:
            def _resolve():
                if fx.get('idle_raises'):
                    raise RuntimeError('x')
                return (float(fx.get('idle_secs') or 0), 0.0)
            _cc.resolve_context_compression_timeouts = _resolve
        class _Self(mod.ContextCompressor):
            def _record_compression_failure_cooldown(self, seconds, stamped):
                _captured['seconds'] = seconds
                _captured['stamped'] = stamped
        _self = _Self.__new__(_Self)
        _self.tail_mode = fx.get('tail_mode')
        try:
            _self.record_timeout_failure(fx.get('error') or '', fx.get('failure_kind') or '')
            return f"{_captured.get('seconds')}|{_captured.get('stamped')}"
        finally:
            if _o1 is not None:
                mod._next_timeout_cooldown = _o1
            if _o2 is not None:
                _cc.resolve_context_compression_timeouts = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
