'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='_ensure_hosted_member_session'
    C_FN='cc690_ensure_hosted_member_session_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        async def _ensure(s,d): return 'sess1'
        _old=getattr(mod,'_room_dispatch',None)
        mod._room_dispatch=_types.SimpleNamespace(_ensure_hosted_member_session=_ensure)
        try: return str(_asyncio.run(mod.APIServerAdapter._ensure_hosted_member_session(_types.SimpleNamespace(),_types.SimpleNamespace())))
        finally: mod._room_dispatch=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
