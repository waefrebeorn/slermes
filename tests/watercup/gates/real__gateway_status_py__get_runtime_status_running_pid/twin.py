'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='get_runtime_status_running_pid'
    C_FN='cc557_runtime_running_pid_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _saved={}
        def _patch(name,val):
            _saved[name]=getattr(mod,name,None); setattr(mod,name,val)
        _patch('_live_pid_from_record',lambda payload: fx.get('pid'))
        _patch('_pid_record_belongs_to_current_profile',lambda payload: bool(fx.get('belongs')))
        _patch('recorded_gateway_home_conflicts',lambda payload,expected_home=None: bool(fx.get('conflicts')))
        _patch('_record_matches_live_gateway_pid',lambda payload,pid,expected_home=None: bool(fx.get('matches_live')))
        try:
            _r=mod.get_runtime_status_running_pid({'gateway_state':fx.get('state')})
            return str(_r) if _r is not None else 'None'
        finally:
            for _n,_v in _saved.items():
                if _v is not None: setattr(mod,_n,_v)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
