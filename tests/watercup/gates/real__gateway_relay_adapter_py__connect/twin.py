'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='connect'
    C_FN='cc741_connect_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        try:
            _asyncio.run(mod.RelayAdapter.connect(_types.SimpleNamespace(_transport=None)))
            return 'none'
        except RuntimeError as _e:
            return 'raised:RuntimeError:'+str(_e)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
