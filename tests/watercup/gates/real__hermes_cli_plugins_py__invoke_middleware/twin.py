'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/plugins.py'
    PY_FN='invoke_middleware'
    C_FN='cc847_invoke_middleware_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _g=mod.invoke_middleware.__globals__
        _old=_g.get('_delivery_manager'); _g['_delivery_manager']=lambda: _types.SimpleNamespace(invoke_middleware=lambda k,**kw: [])
        try:
            _r=mod.invoke_middleware('zzz-kind')
            return str(_r)
        finally: _g['_delivery_manager']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
