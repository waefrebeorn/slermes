'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='_is_gateway_runtime_lock_active_strict'
    C_FN='cc550_lock_active_strict_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        _o1=getattr(mod,'_probe_lock_file',None)
        if _o1 is not None: mod._probe_lock_file=lambda handle: bool(fx.get('probe'))
        _g=mod._is_gateway_runtime_lock_active_strict.__globals__
        _o2=_g.get('open')
        _g.__setitem__('open',lambda path,mode,encoding=None: open(path,mode,encoding=encoding))
        try: return str(mod._is_gateway_runtime_lock_active_strict(_pl.Path('C:/home/gateway.lock')))
        finally:
            if _o1 is not None: mod._probe_lock_file=_o1
            if _o2 is not None: _g['open']=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
