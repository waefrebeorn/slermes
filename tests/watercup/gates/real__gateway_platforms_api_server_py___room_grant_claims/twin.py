'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='APIServerAdapter._room_grant_claims'
    C_FN='cc534_room_grant_claims_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, json as _j, copy as _copy
        _Sub=type('_Sub',(mod.APIServerAdapter,),{'connect':lambda self:None,'disconnect':lambda self:None,'get_chat_info':lambda self,cid:{},'send':lambda self,*a,**kw:None})
        _self=_Sub.__new__(_Sub)
        _o1=getattr(mod,'_room_grants',None)
        _fake=_types.SimpleNamespace(_room_grant_claims=lambda adapter,request,permission=None: _copy.deepcopy(fx.get('claims') or {}))
        if _o1 is not None: mod._room_grants=_fake
        try: return _j.dumps(_self._room_grant_claims(object(),permission='read'),sort_keys=True)
        finally:
            if _o1 is not None: mod._room_grants=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
