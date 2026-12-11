'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='_wait_for_scoped_lock_owner_exit'
    C_FN='cc546_wait_owner_exit_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _states=list(fx.get('states') or ['same'])
        _it=iter(_states)
        _o1=getattr(mod,'_scoped_lock_owner_state',None)
        if _o1 is not None: mod._scoped_lock_owner_state=lambda pid,st: next(_it,_states[-1])
        _o2=getattr(mod.time,'sleep',None)
        if _o2 is not None: mod.time.sleep=lambda s: None
        try: return str(mod._wait_for_scoped_lock_owner_exit(4242,100,attempts=1,delay=0.0))
        finally:
            if _o1 is not None: mod._scoped_lock_owner_state=_o1
            if _o2 is not None: mod.time.sleep=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
