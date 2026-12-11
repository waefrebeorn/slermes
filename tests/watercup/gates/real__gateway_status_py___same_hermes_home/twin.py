'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='_same_hermes_home'
    C_FN='cc563_same_home_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        _seq=iter([fx.get('lc') or '',fx.get('rc') or ''])
        _o1=getattr(mod,'_canonical_hermes_home',None)
        if _o1 is not None: mod._canonical_hermes_home=lambda p: _pl.Path(next(_seq))
        try: return str(mod._same_hermes_home('A','B'))
        finally:
            if _o1 is not None: mod._canonical_hermes_home=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
