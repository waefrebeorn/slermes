'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='_handle_platform_event_callback'
    C_FN='cc704_handle_platform_event_callback_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        _old=mod.__dict__.get('_error_response')
        mod.__dict__['_error_response']=lambda *a,**k: 'err400plat'
        _self=_types.SimpleNamespace(_normalize_callback_platform=lambda p: '')
        _req=_types.SimpleNamespace(match_info={})
        try: return str(_asyncio.run(mod.APIServerAdapter._handle_platform_event_callback(_self,_req)))
        finally: mod.__dict__['_error_response']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
