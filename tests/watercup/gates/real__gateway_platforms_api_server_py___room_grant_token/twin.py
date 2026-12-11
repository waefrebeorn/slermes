'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='_room_grant_token'
    C_FN='cc683_room_grant_token_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _old=getattr(mod,'_room_grants',None)
        _fake=_types.SimpleNamespace(_room_grant_token=lambda req: str(fx.get('token')))
        mod._room_grants=_fake
        try: return str(mod.APIServerAdapter._room_grant_token(_types.SimpleNamespace()))
        finally: mod._room_grants=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
