'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='BasePlatformAdapter.resume_typing_for_chat'
    C_FN='cc658_resume_typing_for_chat_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _self=_types.SimpleNamespace(_typing_paused={str(fx.get('chat'))})
        mod.BasePlatformAdapter.resume_typing_for_chat(_self,str(fx.get('chat')))
        return '{'+', '.join(repr(x) for x in sorted(_self._typing_paused))+'}' if _self._typing_paused else 'set()'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
