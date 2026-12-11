'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='_request_route_conflict_error'
    C_FN='cc478_route_conflict_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _Sub=type('_Sub',(mod.APIServerAdapter,),{'connect':lambda self:None,'disconnect':lambda self:None,'get_chat_info':lambda self,cid:{},'send':lambda self,*a,**kw:None})
        _self=_Sub.__new__(_Sub)
        _o1=getattr(mod.APIServerAdapter,'_session_model_override_for',None)
        if _o1 is not None: mod.APIServerAdapter._session_model_override_for=lambda self,k: {'model':'x'} if fx.get('has_override') else None
        _route={'provider': fx.get('route_provider'),'api_key': fx.get('route_api_key'),'base_url': fx.get('route_base_url')} if fx.get('route_is_dict') else None
        try:
            _r=_self._request_route_conflict_error(session_id='s1',gateway_session_key=None,requested_model=fx.get('requested_model'),requested_provider=fx.get('provider'),route=_route)
            return _r if _r is not None else 'None'
        finally:
            if _o1 is not None: mod.APIServerAdapter._session_model_override_for=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
