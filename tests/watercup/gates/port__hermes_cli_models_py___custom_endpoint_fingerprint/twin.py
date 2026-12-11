'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/models.py'
    PY_FN='_custom_endpoint_fingerprint'
    C_FN='cc813_custom_endpoint_fingerprint_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _key='agent.command_token_source'; _old=_sys.modules.get(_key)
        _fake=_types.ModuleType(_key); _fake.CommandTokenSource=type('CommandTokenSource',(),{})
        _sys.modules[_key]=_fake
        import agent as _agentpkg; _oldattr=getattr(_agentpkg,'command_token_source',None); _agentpkg.command_token_source=_fake
        try:
            _r=mod._custom_endpoint_fingerprint('k','m',None)
            return str(_r)
        finally:
            if _old is None: _sys.modules.pop(_key,None)
            else: _sys.modules[_key]=_old
            _agentpkg.command_token_source=_oldattr

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
