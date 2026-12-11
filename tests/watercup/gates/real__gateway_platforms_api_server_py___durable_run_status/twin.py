'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='APIServerAdapter._durable_run_status'
    C_FN='cc535_durable_run_status_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, json as _j, copy as _copy
        _Sub=type('_Sub',(mod.APIServerAdapter,),{'connect':lambda self:None,'disconnect':lambda self:None,'get_chat_info':lambda self,cid:{},'send':lambda self,*a,**kw:None})
        _self=_Sub.__new__(_Sub)
        _o1=getattr(mod,'_api_runs',None)
        _fake=_types.SimpleNamespace(_durable_run_status=lambda adapter,request,run_id: _copy.deepcopy(fx.get('status')))
        if _o1 is not None: mod._api_runs=_fake
        try:
            _r=_self._durable_run_status(object(),'run1')
            return _j.dumps(_r,sort_keys=True) if _r is not None else 'None'
        finally:
            if _o1 is not None: mod._api_runs=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
