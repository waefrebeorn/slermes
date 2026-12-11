'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='send_image_file'
    C_FN='cc748_send_image_file_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import asyncio as _asyncio
        class _F(mod.RelayAdapter): pass
        async def _lm(*a,**k): return 'local'
        _self=object.__new__(_F); _self._send_local_media=_lm
        _r=_asyncio.run(mod.RelayAdapter.send_image_file(_self,'chat1','/tmp/i.png'))
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
