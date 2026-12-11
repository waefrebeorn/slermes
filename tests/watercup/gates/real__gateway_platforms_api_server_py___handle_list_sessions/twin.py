'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='_handle_list_sessions'
    C_FN='cc691_handle_list_sessions_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        async def _ensure(): return None
        _self=_types.SimpleNamespace(_check_auth=lambda req: None,_ensure_store_async=_ensure,_store_beside=lambda s: None,_session_db_unavailable=lambda: 'unavailable')
        return str(_asyncio.run(mod.APIServerAdapter._handle_list_sessions(_self,_types.SimpleNamespace())))

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
