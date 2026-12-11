'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='_handle_delete_session'
    C_FN='cc692_handle_delete_session_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        async def _get(sid): return (None,'err404')
        _self=_types.SimpleNamespace(_check_auth=lambda req: None,_get_existing_session_or_404=_get)
        _req=_types.SimpleNamespace(match_info={'session_id':'s1'})
        return str(_asyncio.run(mod.APIServerAdapter._handle_delete_session(_self,_req)))

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
