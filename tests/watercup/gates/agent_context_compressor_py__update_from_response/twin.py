'''twin for batch359:update_from_response.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = 'update_from_response'
    C_FN = 'cc359_update_response_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _calls = []
        class _Self(mod.ContextCompressor):
            def _apply_real_prompt_verdict(self):
                _calls.append(['apply_real_prompt_verdict'])
        _self = _Self.__new__(_Self)
        _self.last_prompt_tokens = 0
        _self.last_completion_tokens = 0
        _self.last_total_tokens = 0
        _self._verify_compaction_cleared_threshold = True
        _self.awaiting_real_usage_after_compression = True
        _self.update_from_response(dict(fx.get('usage') or {}))
        return f"{_self.last_prompt_tokens}|{_self.last_completion_tokens}|{_self.last_total_tokens}|{_j.dumps(_calls)}|{_self._verify_compaction_cleared_threshold}|{_self.awaiting_real_usage_after_compression}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
