'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='APIServerAdapter.get_chat_info'
    C_FN='cc699_get_chat_info_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio, json as _json
        _self=_types.SimpleNamespace(_host=str(fx.get('host')),_port=int(fx.get('port')))
        _r=_asyncio.run(mod.APIServerAdapter.get_chat_info(_self,'chat1'))
        return _json.dumps(_r,sort_keys=True)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
