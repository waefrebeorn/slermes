'''twin for batch435:_cache_hit_rate.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_status_bar_mixin.py'
    PY_FN = '_cache_hit_rate'
    C_FN = 'cc435_cache_hit_rate_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _snap = {}
        if fx.get('delta_pct') is not None:
            _snap['cache_hit_pct'] = fx.get('delta_pct')
        _snap['session_cache_read_tokens'] = fx.get('cache_read') or 0
        _snap['session_prompt_tokens'] = fx.get('prompt_total') or 0
        _self = mod.CLIStatusBarMixin.__new__(mod.CLIStatusBarMixin)
        return str(_self._cache_hit_rate(_snap, int(fx.get('precision') or 1)))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
