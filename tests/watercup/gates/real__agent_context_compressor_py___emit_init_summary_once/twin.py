'''twin for batch344:_emit_init_summary_once.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_emit_init_summary_once'
    C_FN = 'cc344_emit_once_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        class _Self(mod.ContextCompressor):
            pass
        _self = _Self.__new__(_Self)
        _self._log_init_summary = bool(fx.get('_log_init_summary'))
        _self.model = fx.get('model') or ''
        _self._resolved_context_length = int(fx.get('resolved') or 0)
        _self.threshold_tokens = int(fx.get('threshold') or 0)
        _self.threshold_percent = float(fx.get('percent') or 0)
        _self.summary_target_ratio = float(fx.get('ratio') or 0)
        _self.tail_token_budget = int(fx.get('tail_budget') or 0)
        _self.provider = fx.get('provider') or ''
        _self.base_url = fx.get('base_url') or ''
        _before = _self._log_init_summary
        _self._emit_init_summary_once()
        return f"{_self._log_init_summary}|{_before and not _self._log_init_summary}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
