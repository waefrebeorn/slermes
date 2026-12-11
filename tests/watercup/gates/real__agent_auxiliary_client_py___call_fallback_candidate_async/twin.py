'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/auxiliary_client.py'
    PY_FN='_call_fallback_candidate_async'
    C_FN='cc871_call_fallback_candidate_async_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, asyncio as _asyncio
        _key='agent.auxiliary_fallback_recovery'; _old=_sys.modules.get(_key)
        _fake=_types.ModuleType(_key); _fake.__dict__.update(_old.__dict__ if _old is not None else {})
        async def _rungs(send,client,kw,**k):
            return await send(client,kw)
        _fake.send_with_parameter_rungs_async=_rungs
        _sys.modules[_key]=_fake
        import agent as _agentpkg; _oldattr=getattr(_agentpkg,'auxiliary_fallback_recovery',None); _agentpkg.auxiliary_fallback_recovery=_fake
        _dest=_types.SimpleNamespace(provider='p1',api_mode=None,base_url='http://x')
        async def _relay(*a,**k):
            return 'resp1'
        async def _drive(steps,attempt):
            return await attempt(steps[0])
        _g=mod._call_fallback_candidate_async.__globals__
        _olds={}
        for _k,_v in [('_plan_fallback_candidate',lambda *a,**k: (_dest,{'model':'m1'},lambda c: c)),('_relay_async_completion',_relay),('_validate_llm_response',lambda r,task=None: r),('_fallback_candidate_ladder',lambda *a,**k: [_types.SimpleNamespace(args=('c1',{'model':'m1'},_dest))]),('_drive_ladder_async',_drive)]:
            _olds[_k]=_g.get(_k); _g[_k]=_v
        try:
            _r=_asyncio.run(mod._call_fallback_candidate_async(object(),'m1','lbl',task='task1',messages=[],temperature=None,max_tokens=None,tools=None,effective_timeout=5.0,effective_extra_body={},reasoning_config=None,classify_as='p1'))
            return str(_r)
        finally:
            for _k in _olds: _g[_k]=_olds[_k]
            if _old is None: _sys.modules.pop(_key,None)
            else: _sys.modules[_key]=_old
            _agentpkg.auxiliary_fallback_recovery=_oldattr

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
