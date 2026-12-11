'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/auxiliary_client.py'
    PY_FN='create'
    C_FN='cc864_create_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        _self=_types.SimpleNamespace(_sync=_types.SimpleNamespace(create=lambda **k: 'resp1'))
        _r=_asyncio.run(mod._AsyncCompletionsAdapter.create(_self,model='m1'))
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
