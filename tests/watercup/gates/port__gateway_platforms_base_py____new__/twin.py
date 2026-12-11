'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='__new__'
    C_FN='cc679_new_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import asyncio as _asyncio
        async def _noop(*a,**k): return None
        _Fake=type('Fake',(mod.BasePlatformAdapter,),{'send':_noop,'connect':_noop,'disconnect':_noop,'get_chat_info':_noop})
        _r=_Fake.__new__(_Fake)
        return type(_r).__name__

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
