'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='__init__'
    C_FN='cc705_init_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        async def _noop(*a,**k): return None
        _Fake=type('Fake',(mod.APIServerAdapter,),{'send':_noop,'connect':_noop,'disconnect':_noop,'get_chat_info':_noop})
        _s=object.__new__(_Fake)
        mod.APIServerAdapter.__init__(_s,_types.SimpleNamespace(enabled=True,extra={}))
        return ','.join(sorted(vars(_s).keys()))

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
