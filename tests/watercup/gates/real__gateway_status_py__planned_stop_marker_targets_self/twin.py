'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='planned_stop_marker_targets_self'
    C_FN='cc557_planned_targets_self_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        _saved={}
        def _patch(name,val):
            _saved[name]=getattr(mod,name,None); setattr(mod,name,val)
        _patch('_get_planned_stop_marker_path',lambda: _pl.Path('C:/home/planned.stop'))
        _patch('_read_live_pid_marker',lambda p,ttl: ({},4242,100) if fx.get('parsed') else None)
        _patch('_pid_marker_names_self',lambda pid,st: bool(fx.get('matches')))
        try: return str(mod.planned_stop_marker_targets_self())
        finally:
            for _n,_v in _saved.items():
                if _v is not None: setattr(mod,_n,_v)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
