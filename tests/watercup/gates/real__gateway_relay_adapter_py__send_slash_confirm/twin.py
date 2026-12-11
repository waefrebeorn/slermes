'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='send_slash_confirm'
    C_FN='cc745_send_slash_confirm_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import asyncio as _asyncio
        class _F(mod.RelayAdapter): pass
        async def _mint(*a,**k): return None
        _self=object.__new__(_F); _self._mint_and_send_prompt=_mint
        _r=_asyncio.run(mod.RelayAdapter.send_slash_confirm(_self,'chat1','T','M','sess1','cf1'))
        return str(_r.success)+'|'+str(_r.error)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
