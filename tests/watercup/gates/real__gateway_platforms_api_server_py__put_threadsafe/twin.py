'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='ThreadSafeAsyncQueue.put_threadsafe'
    C_FN='cc701_put_threadsafe_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _cap={}
        def _call(fn,item): _cap['item']=item
        _self=_types.SimpleNamespace(_loop_ref=_types.SimpleNamespace(call_soon_threadsafe=_call),put_nowait=lambda x: None)
        mod.ThreadSafeAsyncQueue.put_threadsafe(_self,str(fx.get('item')))
        return 'called|'+str(_cap.get('item'))

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
