'''twin for batch357:record_completed_compaction.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = 'record_completed_compaction'
    C_FN = 'cc357_record_completed_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _calls = []
        class _Self(mod.ContextCompressor):
            def _persist_fallback_compression_streak(self):
                _calls.append(['persist_fallback_streak'])
            def _reset_consecutive_overload_aborts(self):
                _calls.append(['reset_overload_aborts'])
        _self = _Self.__new__(_Self)
        _self._structural_no_op_backoff_until = float(fx.get('structural_until') or 0)
        _self._verify_compaction_cleared_threshold = False
        _self._fallback_compression_streak = int(fx.get('streak') or 0)
        _self.quiet_mode = True
        _self.record_completed_compaction(used_fallback=bool(fx.get('used_fallback')), feasibility_skip=bool(fx.get('feasibility_skip')))
        return f"{_j.dumps(_calls)}|{_self._fallback_compression_streak}|{_self._structural_no_op_backoff_until}|{_self._verify_compaction_cleared_threshold}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
