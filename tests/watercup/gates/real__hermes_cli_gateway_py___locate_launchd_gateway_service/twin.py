'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_locate_launchd_gateway_service'
    C_FN='cc601_locate_launchd_service_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _g=mod._locate_launchd_gateway_service.__globals__
        _saved={}
        def _patch(name,val):
            _saved[name]=_g.get(name); _g[name]=val
        _patch('os',_types.SimpleNamespace(getuid=lambda: 501))
        _patch('_launchd_print_service_pid',lambda domain,label: (bool(fx.get('loaded')),int(fx.get('pid') or 0)))
        try: return str(mod._locate_launchd_gateway_service('lbl'))
        finally:
            for _n,_v in _saved.items():
                if _v is not None: _g[_n]=_v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
