'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/auxiliary_client.py'
    PY_FN='_to_async_client'
    C_FN='cc858_to_async_client_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _stub=mod._AuxProbeClientStub(api_key='k1',base_url='http://x')
        _r,_m=mod._to_async_client(_stub,'m1')
        return f"{_r.api_key}|{_m}"

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
