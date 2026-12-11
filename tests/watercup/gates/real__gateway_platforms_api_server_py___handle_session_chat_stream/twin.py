'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='_handle_session_chat_stream'
    C_FN='cc705_handle_session_chat_stream_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        _old=getattr(mod,'_api_runs',None)
        mod._api_runs=_types.SimpleNamespace(_uses_room_run_auth=lambda s,req: False)
        _self=_types.SimpleNamespace(_check_auth=lambda req: None,_draining_response=lambda: None,_pending_agent_requests=0,_concurrency_limited_response=lambda: 'limited')
        try: return str(_asyncio.run(mod.APIServerAdapter._handle_session_chat_stream(_self,_types.SimpleNamespace())))
        finally: mod._api_runs=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
