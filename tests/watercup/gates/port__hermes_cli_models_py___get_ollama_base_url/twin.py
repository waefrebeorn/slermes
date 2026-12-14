'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/models_local.py'
    PY_FN='_get_ollama_base_url'
    C_FN='cc812_get_ollama_base_url_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._get_ollama_base_url.__globals__
        _old=_g.get('_configured_ollama_base_url'); _g['_configured_ollama_base_url']=lambda: 'http://o1'
        try:
            _r=mod._get_ollama_base_url()
            return str(_r)
        finally: _g['_configured_ollama_base_url']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
