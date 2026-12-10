'''twin for batch141:_should_rearm_compression_budget.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_should_rearm_compression_budget'
    C_FN = 'cc141_should_rearm_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        return str(self._mod._should_rearm_compression_budget(fx.get('attempts') or 0, completed_compaction_pending=bool(fx.get('completed_pending')), prompt_tokens=fx.get('prompt_tokens') or 0, threshold_tokens=fx.get('threshold_tokens') or 0))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
