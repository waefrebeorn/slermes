'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/auth.py'
    PY_FN='_resolve_api_key_provider_secret'
    C_FN='cc765_resolve_api_key_provider_secret_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _olds={}
        for _k,_v in [('_credential_profile',lambda p: None),('_model_level_key_env',lambda p: None)]:
            _olds[_k]=mod.__dict__.get(_k); mod.__dict__[_k]=_v
        _key='hermes_cli.config'; _oldm=_sys.modules.get(_key)
        _fake=_types.ModuleType(_key); _fake.__dict__.update(_oldm.__dict__ if _oldm is not None else {}); _fake.get_env_value_prefer_dotenv=lambda v: None
        _sys.modules[_key]=_fake
        try:
            _r=mod._resolve_api_key_provider_secret('x',_types.SimpleNamespace(api_key_env_vars=[]))
            return str(tuple(_r))
        finally:
            for _k in _olds: mod.__dict__[_k]=_olds[_k]
            if _oldm is None: _sys.modules.pop(_key,None)
            else: _sys.modules[_key]=_oldm

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
