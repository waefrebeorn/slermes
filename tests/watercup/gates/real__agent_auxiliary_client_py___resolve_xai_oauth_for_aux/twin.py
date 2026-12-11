'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/auxiliary_client.py'
    PY_FN='_resolve_xai_oauth_for_aux'
    C_FN='cc857_resolve_xai_oauth_for_aux_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _key='hermes_cli.auth'; _old=_sys.modules.get(_key)
        _fake=_types.ModuleType(_key); _fake.__dict__.update(_old.__dict__ if _old is not None else {})
        _fake.DEFAULT_XAI_OAUTH_BASE_URL='http://x'
        _fake._xai_validate_inference_base_url=lambda v,fallback=None: v or fallback
        _fake.resolve_xai_oauth_runtime_credentials=lambda: {}
        _sys.modules[_key]=_fake
        import hermes_cli as _pkg; _oldattr=getattr(_pkg,'auth',None); _pkg.auth=_fake
        _g=mod._resolve_xai_oauth_for_aux.__globals__
        _oldp=_g.get('load_pool'); _g['load_pool']=lambda p: None
        try:
            _r=mod._resolve_xai_oauth_for_aux('m1')
            return 'None' if _r is None else str(_r)
        finally:
            _g['load_pool']=_oldp
            if _old is None: _sys.modules.pop(_key,None)
            else: _sys.modules[_key]=_old
            _pkg.auth=_oldattr

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
