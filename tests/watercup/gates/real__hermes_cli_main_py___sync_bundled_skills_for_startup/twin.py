'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='_sync_bundled_skills_for_startup'
    C_FN='cc642_sync_bundled_skills_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._sync_bundled_skills_for_startup.__globals__
        _saved={}
        def _patch(name,val):
            _saved[name]=_g.get(name); _g[name]=val
        _patch('_is_termux_startup_environment',lambda env=None: bool(fx.get('termux')))
        _patch('_termux_bundled_skills_sync_needed',lambda: bool(fx.get('needed')))
        try: return str(mod._sync_bundled_skills_for_startup())
        finally:
            for _n,_v in _saved.items():
                if _v is not None: _g[_n]=_v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
