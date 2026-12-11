'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/context_compressor.py'
    PY_FN='_refresh_durable_guards'
    C_FN='cc484_refresh_guards_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _obj=mod.ContextCompressor.__new__(mod.ContextCompressor)
        def _cd(refresh=False):
            if fx.get('cooldown_raises'): raise RuntimeError('x')
        def _lc():
            if fx.get('count_raises'): raise RuntimeError('x')
        _obj.get_active_compression_failure_cooldown=_cd; _obj._load_ineffective_compression_count=_lc
        _obj._refresh_durable_guards()
        return f"{'raise' if fx.get('cooldown_raises') else 'ok'}|{'raise' if fx.get('count_raises') else 'ok'}"

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
