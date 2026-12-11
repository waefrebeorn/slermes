'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='BasePlatformAdapter._dispatch_active_session_command'
    C_FN='cc677_dispatch_active_session_command_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio, sys as _sys
        _cap={}
        async def _disp(s,ev,sk,cmd): _cap['cmd']=cmd
        _fake=_types.ModuleType('gateway.platforms.base_session_command'); _fake.dispatch_active_session_command=_disp
        _saved=_sys.modules.get('gateway.platforms.base_session_command'); _sys.modules['gateway.platforms.base_session_command']=_fake
        try:
            _asyncio.run(mod.BasePlatformAdapter._dispatch_active_session_command(_types.SimpleNamespace(),_types.SimpleNamespace(),'sess1',str(fx.get('cmd'))))
            return 'dispatched:'+str(_cap.get('cmd'))
        finally:
            if _saved is None: _sys.modules.pop('gateway.platforms.base_session_command',None)
            else: _sys.modules['gateway.platforms.base_session_command']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
