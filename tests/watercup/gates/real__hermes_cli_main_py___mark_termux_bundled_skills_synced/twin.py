'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='_mark_termux_bundled_skills_synced'
    C_FN='cc642_mark_termux_synced_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._mark_termux_bundled_skills_synced.__globals__
        _saved=_g.get('_is_termux_startup_environment'); _g['_is_termux_startup_environment']=lambda env=None: bool(fx.get('termux'))
        try:
            mod._mark_termux_bundled_skills_synced()
            return 'done'
        finally:
            if _saved is not None: _g['_is_termux_startup_environment']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
