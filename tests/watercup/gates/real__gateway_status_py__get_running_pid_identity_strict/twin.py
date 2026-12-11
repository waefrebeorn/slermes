'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='get_running_pid_identity_strict'
    C_FN='cc552_pid_identity_strict_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        _saved={}
        def _patch(name,val):
            _saved[name]=getattr(mod,name,None); setattr(mod,name,val)
        _patch('_get_gateway_lock_path',lambda p: _pl.Path('C:/home/gateway.lock'))
        _seq=iter([True,bool(fx.get('lock_exists'))])
        _patch('_strict_path_exists',lambda p,label: next(_seq,True))
        _patch('_is_gateway_runtime_lock_active_strict',lambda p: False)
        try:
            _r=mod.get_running_pid_identity_strict(_pl.Path('C:/home/gateway.pid'))
            return str(_r) if _r is not None else 'None'
        finally:
            for _n,_v in _saved.items():
                if _v is not None: setattr(mod,_n,_v)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
