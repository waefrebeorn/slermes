'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='_release_pending_api_work'
    C_FN='cc685_release_pending_api_work_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _ad=_types.SimpleNamespace(_pending_agent_requests=int(fx.get('count')))
        _res={"active":True,"detached":False}
        mod._release_pending_api_work(_ad,_res)
        return str(_ad._pending_agent_requests)+'|'+str(_res["active"])

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
