'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run_turn.py'
    PY_FN='GatewayRunner._handle_message_with_agent'
    C_FN='cc1033_handle_message_with_agent_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, sys as _sys, asyncio as _aio
        async def _pre(*a,**k): return (None,'early1')
        _fake=_types.ModuleType('gateway.run_turn_setup_guard'); _fake.run_preagent_setup=_pre
        _saved=_sys.modules.get('gateway.run_turn_setup_guard'); _sys.modules['gateway.run_turn_setup_guard']=_fake
        _src=_types.SimpleNamespace(platform=_types.SimpleNamespace(value='cli'),user_id='u1',chat_id='c1')
        _ev=_types.SimpleNamespace(text='hi',reply_to_message_id=None)
        try:
            _r=_aio.run(mod.GatewayRunner._handle_message_with_agent(_types.SimpleNamespace(),_ev,_src,'qk1',1))
            return str(_r)
        finally:
            if _saved is None: _sys.modules.pop('gateway.run_turn_setup_guard',None)
            else: _sys.modules['gateway.run_turn_setup_guard']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
