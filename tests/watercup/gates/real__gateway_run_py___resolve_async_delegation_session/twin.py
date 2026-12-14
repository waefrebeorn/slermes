'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run_notifications_ownership.py'
    PY_FN='GatewayRunner._resolve_async_delegation_session'
    C_FN='cc1029_resolve_async_delegation_session_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _aio
        async def _lk(*a,**k): return ('unknown','pin1',None)
        async def _rq(*a,**k): return 'entry1'
        _self=_types.SimpleNamespace(persistence=_types.SimpleNamespace(),_current_session_run_generation=lambda k: 1,session_store=_types.SimpleNamespace(),_lookup_completion_owner=_lk,_requeue_uncertain_completion=_rq)
        _e=_types.SimpleNamespace(session_key='sk1',session_id='sid1')
        _r=_aio.run(mod.GatewayRunner._resolve_async_delegation_session(_self,_e,'pin1'))
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
