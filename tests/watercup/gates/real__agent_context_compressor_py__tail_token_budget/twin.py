'''twin for batch345:tail_token_budget.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = 'tail_token_budget'
    C_FN = 'cc345_tail_budget_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, 'lean_tail_budget', None)
        _o2 = getattr(mod, 'TAIL_MAX_CONTEXT_FRACTION', None)
        if _o1 is not None:
            mod.lean_tail_budget = lambda ctx, thr: int(fx.get('lean_budget') or 0)
        if _o2 is not None:
            mod.TAIL_MAX_CONTEXT_FRACTION = float(fx.get('fraction') or 0)
        class _Self(mod.ContextCompressor):
            pass
        _self = _Self.__new__(_Self)
        _self._tail_token_budget = fx.get('cached')
        _self.tail_mode = fx.get('tail_mode') or 'lean'
        _self.context_length = int(fx.get('context_length') or 0)
        _self.threshold_tokens = int(fx.get('threshold_tokens') or 0)
        _self.summary_target_ratio = float(fx.get('summary_ratio') or 0)
        try:
            return str(_self.tail_token_budget)
        finally:
            if _o1 is not None:
                mod.lean_tail_budget = _o1
            if _o2 is not None:
                mod.TAIL_MAX_CONTEXT_FRACTION = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
