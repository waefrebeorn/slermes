'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='_read_json_body'
    C_FN='cc693_read_json_body_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        async def _badjson(): raise ValueError('bad')
        _req=_types.SimpleNamespace(json=_badjson)
        _old=mod.__dict__.get('_error_response')
        mod.__dict__['_error_response']=lambda *a,**k: 'err400'
        try:
            _body,_err=_asyncio.run(mod.APIServerAdapter._read_json_body(_types.SimpleNamespace(),_req))
            return str(len(_body))+'|'+str(_err)
        finally: mod.__dict__['_error_response']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
