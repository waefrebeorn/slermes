'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/auxiliary_client.py'
    PY_FN='_call_llm_impl'
    C_FN='cc874_call_llm_impl_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _req=_types.SimpleNamespace(client=object(),kwargs={'model':'m1'},request_provider='p1',base_info=None,resolved_base_url='http://x',resolved_provider='p1',final_model='m1',resolved_api_mode=None)
        _g=mod._call_llm_impl.__globals__
        _olds={}
        for _k,_v in [('_plan_aux_call',lambda *a,**k: (_req,{},{})),('_provider_requires_stream',lambda *a,**k: False),('_relay_sync_completion',lambda *a,**k: 'resp1'),('_validate_llm_response',lambda r,*a,**k: r),('_create_with_progress',lambda *a,**k: 'resp1')]:
            _olds[_k]=_g.get(_k); _g[_k]=_v
        try:
            _r=mod._call_llm_impl(task='task1',messages=[])
            return str(_r)
        finally:
            for _k in _olds: _g[_k]=_olds[_k]

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
