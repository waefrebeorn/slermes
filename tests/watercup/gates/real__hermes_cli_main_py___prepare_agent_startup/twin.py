'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='_prepare_agent_startup'
    C_FN='cc645_prepare_agent_startup_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _g=mod._prepare_agent_startup.__globals__
        _saved=_g.get('_bypass_chat_launch'); _g['_bypass_chat_launch']=lambda args: bool(fx.get('bypass'))
        try:
            mod._prepare_agent_startup(_types.SimpleNamespace(yolo=False,command='chat'))
            return 'done'
        finally:
            if _saved is not None: _g['_bypass_chat_launch']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
