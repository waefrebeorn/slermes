'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='_session_model_override_for'
    C_FN='cc478_session_override_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, json as _j
        _Sub=type('_Sub',(mod.APIServerAdapter,),{'connect':lambda self:None,'disconnect':lambda self:None,'get_chat_info':lambda self,cid:{},'send':lambda self,*a,**kw:None})
        _self=_Sub.__new__(_Sub)
        _gr=__import__('gateway.run',fromlist=['_gateway_runner_ref'])
        _o1=getattr(_gr,'_gateway_runner_ref',None)
        def _ref():
            if fx.get('runner_none'): return None
            return _types.SimpleNamespace(_session_model_overrides={'k1': fx.get('override')})
        _gr._gateway_runner_ref=_ref
        try:
            _r=_self._session_model_override_for('k1' if fx.get('has_key') else None)
            return _j.dumps(_r,sort_keys=True) if _r is not None else 'None'
        finally:
            if _o1 is not None: _gr._gateway_runner_ref=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
