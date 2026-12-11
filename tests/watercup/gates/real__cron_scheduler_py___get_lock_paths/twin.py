'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='cron/scheduler.py'
    PY_FN='_get_lock_paths'
    C_FN='cc447_get_lock_paths_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        _o1=getattr(mod,'_get_hermes_home',None)
        if _o1 is not None: mod._get_hermes_home=lambda: _pl.Path(fx.get('home') or '')
        try:
            _d,_f=mod._get_lock_paths(); return f"{_d}|{_f}"
        finally:
            if _o1 is not None: mod._get_hermes_home=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
