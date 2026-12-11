'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='APIServerAdapter._effective_session_runtime_request'
    C_FN='cc535_effective_runtime_req_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import json as _j, copy as _copy
        _Sub=type('_Sub',(mod.APIServerAdapter,),{'connect':lambda self:None,'disconnect':lambda self:None,'get_chat_info':lambda self,cid:{},'send':lambda self,*a,**kw:None})
        _self=_Sub.__new__(_Sub)
        _o1=getattr(mod.APIServerAdapter,'_session_runtime_request_from_body',None)
        _o2=getattr(mod.APIServerAdapter,'_runtime_request_from_persisted_session_lock',None)
        if _o1 is not None: mod.APIServerAdapter._session_runtime_request_from_body=lambda self,body: _copy.deepcopy(fx.get('from_body') or {})
        if _o2 is not None: mod.APIServerAdapter._runtime_request_from_persisted_session_lock=lambda self,session,body: _copy.deepcopy(fx.get('from_lock'))
        try: return _j.dumps(_self._effective_session_runtime_request(session=None,body={}),sort_keys=True)
        finally:
            if _o1 is not None: mod.APIServerAdapter._session_runtime_request_from_body=_o1
            if _o2 is not None: mod.APIServerAdapter._runtime_request_from_persisted_session_lock=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
