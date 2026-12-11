'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='BasePlatformAdapter.send_image_file'
    C_FN='cc670_send_image_file_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        async def _fb(*a,**k): return _types.SimpleNamespace(success=True,error='fallback')
        _self=_types.SimpleNamespace(_send_media_fallback_notice=_fb)
        _r=_asyncio.run(mod.BasePlatformAdapter.send_image_file(_self,'chat1','/i.png'))
        return str(_r.success)+'|'+str(_r.error)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
