'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='get_running_pid'
    C_FN='cc564_get_running_pid_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        _saved={}
        def _patch(name,val):
            _saved[name]=getattr(mod,name,None); setattr(mod,name,val)
        _patch('is_gateway_runtime_lock_active',lambda p=None: False)
        _patch('get_runtime_status_running_pid',lambda: fx.get('pid'))
        _patch('_cleanup_invalid_pid_path',lambda p,cleanup_stale=True,unlink_lock=True: None)
        _patch('_get_pid_path',lambda: _pl.Path('C:/home/gateway.pid'))
        _patch('_get_gateway_lock_path',lambda p=None: _pl.Path('C:/home/gateway.lock'))
        try:
            _r=mod.get_running_pid()
            return str(_r) if _r is not None else 'None'
        finally:
            for _n,_v in _saved.items():
                if _v is not None: setattr(mod,_n,_v)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
