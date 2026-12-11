'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='BasePlatformAdapter.send_draft'
    C_FN='cc670_send_draft_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        try:
            _asyncio.run(mod.BasePlatformAdapter.send_draft(_types.SimpleNamespace(),'chat1',1,'hi'))
            return 'done'
        except NotImplementedError as e:
            return 'raised:'+type(e).__name__+'|'+str(e)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
