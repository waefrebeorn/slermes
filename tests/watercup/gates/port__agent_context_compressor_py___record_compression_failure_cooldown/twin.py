'''twin for batch353:_record_compression_failure_cooldown.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_record_compression_failure_cooldown'
    C_FN = 'cc353_record_cooldown_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _o1 = getattr(mod, 'time', None)
        if _o1 is not None:
            mod.time = _types.SimpleNamespace(monotonic=lambda: float(fx.get('now_mono') or 0), time=lambda: float(fx.get('now_wall') or 0))
        class _Self(mod.ContextCompressor):
            def _durable_write(self, op, label, *a, **kw):
                return bool(fx.get('write_ok'))
        _self = _Self.__new__(_Self)
        _self._summary_failure_cooldown_until = float(fx.get('current_until') or 0)
        _self._last_summary_error = None
        _self._session_db = object() if fx.get('has_db') else None
        _self._session_id = 's1' if fx.get('has_sid') else ''
        _self._cooldown_persist_failed = False
        try:
            _self._record_compression_failure_cooldown(float(fx.get('cooldown_secs') or 0), fx.get('error'))
            _pf = _self._cooldown_persist_failed if (fx.get('has_db') and fx.get('has_sid')) else '-'
            return f"{_self._summary_failure_cooldown_until}|{_pf}|{_self._last_summary_error or ''}"
        finally:
            if _o1 is not None:
                mod.time = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
