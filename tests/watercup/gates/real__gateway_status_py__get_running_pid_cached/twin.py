'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='get_running_pid_cached'
    C_FN='cc549_get_running_cached_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _o1=getattr(mod,'get_running_pid',None)
        if _o1 is not None: mod.get_running_pid=lambda pid_path=None,cleanup_stale=True: fx.get('pid')
        try:
            _r=mod.get_running_pid_cached(ttl_seconds=float(fx.get('ttl') or 0))
            return str(_r) if _r is not None else 'None'
        finally:
            if _o1 is not None: mod.get_running_pid=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
