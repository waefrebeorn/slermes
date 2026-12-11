'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='_get_platform_callback_adapter'
    C_FN='cc687_get_platform_callback_adapter_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _req=_types.SimpleNamespace(app={})
        _self=_types.SimpleNamespace(gateway_runner=None)
        _r=mod.APIServerAdapter._get_platform_callback_adapter(_self,_req,'telegram')
        return 'None' if _r is None else 'found'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
