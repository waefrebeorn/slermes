'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/models_local.py'
    PY_FN='_get_ollama_native_headers'
    C_FN='cc812_get_ollama_native_headers_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _key='agent.command_token_source'; _old=_sys.modules.get(_key)
        _fake=_types.ModuleType(_key); _fake.materialize_probe_api_key=lambda k: None
        _sys.modules[_key]=_fake
        import agent as _agentpkg; _oldattr=getattr(_agentpkg,'command_token_source',None); _agentpkg.command_token_source=_fake
        _g=mod._get_ollama_native_headers.__globals__
        _oldc=_g.get('_configured_ollama_base_url'); _g['_configured_ollama_base_url']=lambda: ''
        try:
            _r=mod._get_ollama_native_headers(None)
            return str(_r)
        finally:
            _g['_configured_ollama_base_url']=_oldc
            if _old is None: _sys.modules.pop(_key,None)
            else: _sys.modules[_key]=_old
            _agentpkg.command_token_source=_oldattr

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
