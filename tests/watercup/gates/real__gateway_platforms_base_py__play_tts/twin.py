'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='BasePlatformAdapter.play_tts'
    C_FN='cc672_play_tts_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        async def _voice(**k): return _types.SimpleNamespace(success=True,error='voice')
        _self=_types.SimpleNamespace(send_voice=_voice)
        _r=_asyncio.run(mod.BasePlatformAdapter.play_tts(_self,'chat1','/a.mp3'))
        return str(_r.success)+'|'+str(_r.error)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
