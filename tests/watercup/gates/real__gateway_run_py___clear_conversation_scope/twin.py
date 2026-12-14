'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run_agent_cache.py'
    PY_FN='GatewayRunner._clear_conversation_scope'
    C_FN='cc1005_clear_conversation_scope_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _self=_types.SimpleNamespace(_peek_session_state=lambda k: None,_clear_session_boundary_security_state=lambda k: None)
        _r=mod.GatewayRunner._clear_conversation_scope(_self,'sk1',reason='new')
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
