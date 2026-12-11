'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/auxiliary_client.py'
    PY_FN='_acreate_with_stream'
    C_FN='cc856_acreate_with_stream_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        _g=mod._acreate_with_progress.__globals__
        _olds={}
        for _k,_v in [('bypass_chat_sdk_request_transform',lambda kw,c: kw),('_notify_aux_dispatch',lambda *a,**k: None),('_aux_progress_active',lambda: False),('_async_client_streams_internally',lambda c: False),('_notify_aux_provider_response',lambda *a,**k: None)]:
            _olds[_k]=_g.get(_k); _g[_k]=_v
        async def _create(**k):
            return 'resp1'
        _c=_types.SimpleNamespace(chat=_types.SimpleNamespace(completions=_types.SimpleNamespace(create=_create)))
        try:
            _r=_asyncio.run(mod._acreate_with_progress(_c,{'model':'m'}))
            return str(_r)
        finally:
            for _k in _olds: _g[_k]=_olds[_k]

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
