'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='consume_planned_stop_marker_for_self'
    C_FN='cc548_consume_planned_stop_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        _saved={}
        def _patch(name,val):
            _saved[name]=getattr(mod,name,None); setattr(mod,name,val)
        _patch('_get_planned_stop_marker_path',lambda: _pl.Path('C:/home/planned.stop'))
        _patch('_update_pause_on_disk',lambda: bool(fx.get('paused')))
        _patch('_consume_pid_marker_for_self',lambda p,ttl_s=0,on_consume=None,keep=False: bool(fx.get('result')))
        _patch('_unlink_quietly',lambda p: None)
        try: return str(mod.consume_planned_stop_marker_for_self())
        finally:
            for _n,_v in _saved.items():
                if _v is not None: setattr(mod,_n,_v)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
