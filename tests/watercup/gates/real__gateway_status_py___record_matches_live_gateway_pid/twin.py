'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='_record_matches_live_gateway_pid'
    C_FN='cc544_record_matches_live_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        _saved={}
        def _patch(name,val):
            _saved[name]=getattr(mod,name,None); setattr(mod,name,val)
        _patch('_read_process_cmdline',lambda pid: fx.get('live_cmdline'))
        _patch('_record_looks_like_gateway',lambda record: bool(fx.get('record_looks')))
        _patch('looks_like_gateway_runtime_command_line',lambda c: bool(fx.get('runtime_looks')))
        _patch('_host_gateway_serves_home',lambda pid,home: bool(fx.get('host_serves')))
        _patch('_command_line_belongs_to_profile',lambda cmd,home: bool(fx.get('belongs')))
        try:
            _exp=_pl.Path('C:/home1') if fx.get('has_expected') else None
            return str(mod._record_matches_live_gateway_pid({},4242,expected_home=_exp))
        finally:
            for _n,_v in _saved.items():
                if _v is not None: setattr(mod,_n,_v)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
