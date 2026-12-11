'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='RelayAdapter._localize_inbound_media'
    C_FN='cc530_localize_media_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import asyncio as _asyncio, sys as _sys, types as _types
        _cap={'called':False}
        _fake=_types.ModuleType('gateway.relay.adapter_inbound_media')
        async def _loc(event,getter):
            _cap['called']=True
        _fake.localize_inbound_media=_loc
        _saved=_sys.modules.get('gateway.relay.adapter_inbound_media'); _sys.modules['gateway.relay.adapter_inbound_media']=_fake
        _obj=mod.RelayAdapter.__new__(mod.RelayAdapter)
        try:
            _asyncio.run(_obj._localize_inbound_media(object()))
            return str(_cap['called'])
        finally:
            if _saved is None: _sys.modules.pop('gateway.relay.adapter_inbound_media',None)
            else: _sys.modules['gateway.relay.adapter_inbound_media']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
