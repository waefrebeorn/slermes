'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='send_draft'
    C_FN='cc745_send_draft_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import asyncio as _asyncio
        class _F(mod.RelayAdapter): pass
        _self=object.__new__(_F); _self.supports_draft_streaming=lambda *a,**k: False
        try:
            _asyncio.run(mod.RelayAdapter.send_draft(_self,'chat1',1,'hi'))
            return 'none'
        except NotImplementedError as _e:
            return 'raised:NotImplementedError:'+str(_e)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
