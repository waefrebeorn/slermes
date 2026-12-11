'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/auxiliary_client.py'
    PY_FN='_relay_auxiliary_call_async'
    C_FN='cc869_relay_auxiliary_call_async_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        from contextlib import contextmanager as _cm
        @_cm
        def _noop_scope(args,kwargs):
            yield
        import asyncio as _asyncio
        _g=mod._relay_auxiliary_call_async.__globals__
        _old=_g.get('_relay_aux_call_scope'); _g['_relay_aux_call_scope']=_noop_scope
        async def _cb():
            return 'resp1'
        try:
            _wrapped=mod._relay_auxiliary_call_async(_cb)
            _r=_asyncio.run(_wrapped())
            return str(_r)
        finally: _g['_relay_aux_call_scope']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
