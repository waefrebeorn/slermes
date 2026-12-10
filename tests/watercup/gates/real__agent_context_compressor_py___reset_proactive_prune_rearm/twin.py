'''twin for batch351:_reset_proactive_prune_rearm.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_reset_proactive_prune_rearm'
    C_FN = 'cc351_reset_rearm_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        class _Self(mod.ContextCompressor):
            pass
        _self = _Self.__new__(_Self)
        _self._proactive_prune_rearm_tokens = int(fx.get('rearm') or 0)
        _self._proactive_prune_cold_credit = int(fx.get('cold') or 0)
        _self._last_reclaim_block_warn = ('x', 1)
        _self._reset_proactive_prune_rearm()
        return f"{_self._proactive_prune_rearm_tokens}|{_self._proactive_prune_cold_credit}|{_self._last_reclaim_block_warn}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
