'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd_fleet.py'
    PY_FN='_wait_for_service_active'
    C_FN='cc800_wait_for_service_active_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _g=mod._wait_for_service_active.__globals__
        _olds={}
        for _k,_v in [('_systemctl',lambda *a,**k: _types.SimpleNamespace(stdout='active\n')),('_time',_types.SimpleNamespace(monotonic=lambda: 0.0,sleep=lambda s: None))]:
            _olds[_k]=_g.get(_k); _g[_k]=_v
        try:
            _r=mod._wait_for_service_active(['systemctl'],'svc')
            return str(_r)
        finally:
            for _k in _olds: _g[_k]=_olds[_k]

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
