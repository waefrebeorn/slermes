'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='_cleanup_invalid_pid_path'
    C_FN='cc543_cleanup_invalid_pid_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _cap={'cleared':False,'unlinked':False}
        _o1=getattr(mod,'_clear_running_pid_cache',None)
        if _o1 is not None: mod._clear_running_pid_cache=lambda: _cap.update(cleared=True)
        class _P:
            def unlink(self,missing_ok=False): _cap['unlinked']=True
        try:
            mod._cleanup_invalid_pid_path(_P(),cleanup_stale=bool(fx.get('cleanup_stale')))
            return f"{_cap['cleared']}|{_cap['unlinked']}"
        finally:
            if _o1 is not None: mod._clear_running_pid_cache=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
