'''twin for batch335:_automatic_compression_blocked_locally.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_automatic_compression_blocked_locally'
    C_FN = 'cc335_blocked_locally_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, json as _j
        _calls = []
        _o1 = getattr(mod, 'time', None)
        if _o1 is not None:
            mod.time = _types.SimpleNamespace(monotonic=lambda: float(fx.get('now_mono') or 0), time=lambda: float(fx.get('now_wall') or 0))
        class _Self(mod.ContextCompressor):
            def _tripped(self):
                return bool(fx.get('tripped'))
            def _set_anti_thrash_recovery_deadline(self, value):
                _calls.append(['set_deadline', str(value)])
            def _record_ineffective_compression_verdict(self, strikes):
                _calls.append(['record_verdict', str(strikes)])
        _self = _Self.__new__(_Self)
        _self._summary_failure_cooldown_until = float(fx.get('cooldown_until') or 0)
        _self._structural_no_op_backoff_until = float(fx.get('structural_until') or 0)
        _self._ineffective_compression_count = int(fx.get('ineffective_count') or 0)
        _self._anti_thrash_recovery_deadline = float(fx.get('recovery_deadline') or 0)
        _self._ANTI_THRASH_RECOVERY_SECONDS = float(fx.get('recovery_secs') or 0)
        _self.quiet_mode = True
        try:
            _r = _self._automatic_compression_blocked_locally(ignore_cooldown=bool(fx.get('ignore_cooldown')))
            return f"{_r}|{_j.dumps(_calls)}"
        finally:
            if _o1 is not None:
                mod.time = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
