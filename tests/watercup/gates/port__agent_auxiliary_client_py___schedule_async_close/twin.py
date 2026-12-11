'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/auxiliary_client.py'
    PY_FN='_schedule_async_close'
    C_FN='cc468_schedule_async_close_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import asyncio as _aio
        _cap={'force':False}
        _o1=getattr(mod,'_force_close_async_httpx',None)
        if _o1 is not None: mod._force_close_async_httpx=lambda c: _cap.update(force=True)
        async def _close(): return None
        try:
            mod._schedule_async_close(_close(), object())
            return str(bool(_cap['force']))
        finally:
            if _o1 is not None: mod._force_close_async_httpx=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
