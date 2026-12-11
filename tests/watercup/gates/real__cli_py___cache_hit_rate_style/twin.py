'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/cli_status_bar_mixin.py'
    PY_FN='_cache_hit_rate_style'
    C_FN='cc448_cache_style_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _self=mod.CLIStatusBarMixin.__new__(mod.CLIStatusBarMixin)
        _r=_self._cache_hit_rate_style(float(fx.get('pct') or 0))
        return 'good-render' if 'good' in _r else ('warn-render' if 'warn' in _r else 'bad-render')

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
