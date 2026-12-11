'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='get_process_start_time'
    C_FN='cc561_get_start_time_pub_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _o1=getattr(mod,'_get_process_start_time',None)
        if _o1 is not None: mod._get_process_start_time=lambda pid: fx.get('start')
        try:
            _r=mod.get_process_start_time(4242)
            return str(_r) if _r is not None else 'None'
        finally:
            if _o1 is not None: mod._get_process_start_time=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
