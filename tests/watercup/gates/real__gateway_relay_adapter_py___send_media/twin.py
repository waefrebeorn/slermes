'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='_send_media'
    C_FN='cc734_send_media_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        _self=_types.SimpleNamespace(_transport=None)
        _r=_asyncio.run(mod.RelayAdapter._send_media(_self,'chat1',media_kind='image',source='x',source_is_path=False))
        return 'None' if _r is None else str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
