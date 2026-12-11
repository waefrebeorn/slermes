'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='_scoped_lock_owner_state'
    C_FN='cc545_scoped_owner_state_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _o1=getattr(mod,'_pid_exists',None); _o2=getattr(mod,'_get_process_start_time',None)
        if _o1 is not None: mod._pid_exists=lambda pid: bool(fx.get('exists'))
        if _o2 is not None: mod._get_process_start_time=lambda pid: fx.get('live_start')
        try: return mod._scoped_lock_owner_state(4242,int(fx.get('owner_start') or 0))
        finally:
            if _o1 is not None: mod._pid_exists=_o1
            if _o2 is not None: mod._get_process_start_time=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
