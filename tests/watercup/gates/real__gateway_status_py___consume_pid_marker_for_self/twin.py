'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='_consume_pid_marker_for_self'
    C_FN='cc551_consume_pid_marker_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        _saved={}
        def _patch(name,val):
            _saved[name]=getattr(mod,name,None); setattr(mod,name,val)
        _patch('_read_live_pid_marker',lambda path,ttl_s: None if fx.get('parsed_none') else ({},4242,100))
        _patch('_get_process_hermes_home',lambda: _pl.Path('C:/home'))
        _patch('_same_hermes_home',lambda a,b: True)
        _patch('_pid_marker_names_self',lambda pid,st: bool(fx.get('matches')))
        _patch('_unlink_quietly',lambda p: None)
        try: return str(mod._consume_pid_marker_for_self(_pl.Path('C:/home/m.marker'),ttl_s=60))
        finally:
            for _n,_v in _saved.items():
                if _v is not None: setattr(mod,_n,_v)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
