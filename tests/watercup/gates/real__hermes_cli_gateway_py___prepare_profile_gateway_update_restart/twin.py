'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_prepare_profile_gateway_update_restart'
    C_FN='cc611_prepare_update_restart_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._prepare_profile_gateway_update_restart.__globals__
        _saved={}
        def _patch(name,val):
            _saved[name]=_g.get(name); _g[name]=val
        _patch('_capture_gateway_argv',lambda pid: [])
        _patch('launch_detached_profile_gateway_restart',lambda profile,pid: False)
        try:
            _r=mod._prepare_profile_gateway_update_restart('default',4242)
            return str(_r) if _r is not None else 'None'
        finally:
            for _n,_v in _saved.items():
                if _v is not None: _g[_n]=_v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
