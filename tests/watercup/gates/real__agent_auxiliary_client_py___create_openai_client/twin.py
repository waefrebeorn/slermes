'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/auxiliary_client.py'
    PY_FN='_create_openai_client'
    C_FN='cc852_create_openai_client_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._create_openai_client.__globals__
        _old=_g.get('_aux_probe_active'); _g['_aux_probe_active']=lambda: True
        try:
            _r=mod._create_openai_client(api_key='k1',base_url='http://x')
            return f"{_r.api_key}|{_r.base_url}"
        finally: _g['_aux_probe_active']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
