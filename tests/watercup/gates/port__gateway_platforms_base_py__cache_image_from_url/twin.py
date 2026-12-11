'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='cache_image_from_url'
    C_FN='cc678_cache_image_from_url_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import asyncio as _asyncio
        async def _fake(*a,**k): return '/cache/x.jpg'
        _cap={}
        async def _fake2(*a,**k):
            _cap.update(k); return '/cache/x.jpg'
        _old=mod.__dict__.get('_cache_media_from_url')
        mod.__dict__['_cache_media_from_url']=_fake2
        try:
            _r=_asyncio.run(mod.cache_image_from_url('http://x/i.png'))
            return str(_cap.get('media_type'))+'|'+str(_r)
        finally:
            if _old is not None: mod.__dict__['_cache_media_from_url']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
