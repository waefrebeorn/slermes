'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/auth.py'
    PY_FN='_poll_for_token'
    C_FN='cc768_poll_for_token_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _resp=_types.SimpleNamespace(status_code=200,json=lambda: {'access_token':'t'},text='{}')
        _client=_types.SimpleNamespace(post=lambda url,**k: _resp)
        _r=mod._poll_for_token(_client,'https://p','cid','dc',100,5)
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
