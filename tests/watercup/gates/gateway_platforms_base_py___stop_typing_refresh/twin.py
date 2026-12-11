'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='BasePlatformAdapter._stop_typing_refresh'
    C_FN='cc662_stop_typing_refresh_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        async def _noop(*a,**k): return None
        _self=_types.SimpleNamespace(_typing_paused=set(),_stop_typing_quietly=_noop)
        _asyncio.run(mod.BasePlatformAdapter._stop_typing_refresh(_self,'chat1'))
        return 'done|' + (repr(_self._typing_paused) if _self._typing_paused else 'set()')

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
