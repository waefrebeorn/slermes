'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='GatewayRunner._set_session_env'
    C_FN='cc987_set_session_env_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        from gateway.config import Platform as _PF
        from gateway.session import SessionContext as _SC, SessionSource as _SS
        _src=_SS(platform=_PF.TELEGRAM,chat_id='c1',chat_type='dm',chat_name='n1',user_id='u1',user_name='un1')
        _ctx=_SC(source=_src,connected_platforms=[],home_channels={})
        _self=_types.SimpleNamespace(adapters={})
        _r=mod.GatewayRunner._set_session_env(_self,_ctx)
        return str(len(_r))

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
