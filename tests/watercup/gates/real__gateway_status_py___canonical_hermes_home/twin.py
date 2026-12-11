'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='_canonical_hermes_home'
    C_FN='cc563_canonical_home_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        class _FakePath:
            def __init__(self,p): self._p=str(p)
            def expanduser(self): return self
            def resolve(self,strict=False): return _pl.Path(fx.get('resolved') or '')
        _o1=getattr(mod,'Path',None)
        if _o1 is not None: mod.__dict__['Path']=_FakePath
        try: return str(mod._canonical_hermes_home('~/hermes'))
        finally:
            if _o1 is not None: mod.__dict__['Path']=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
