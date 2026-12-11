'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='_normalize_room_dispatch'
    C_FN='cc690_normalize_room_dispatch_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        async def _norm(s,req,body,_api_server=None): return ({'ok':True},None)
        _old=getattr(mod,'_room_dispatch',None)
        mod._room_dispatch=_types.SimpleNamespace(_normalize_room_dispatch=_norm)
        try:
            _body,_resp=_asyncio.run(mod.APIServerAdapter._normalize_room_dispatch(_types.SimpleNamespace(),_types.SimpleNamespace(),{}))
            return str(_body.get('ok'))+'|'+str(_resp)
        finally: mod._room_dispatch=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
