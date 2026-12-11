'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='BasePlatformAdapter._queue_text_debounce'
    C_FN='cc663_queue_text_debounce_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        async def _main():
            _store={}
            _self=_types.SimpleNamespace(_text_debounce_store=lambda: _store,_text_debounce_delay=lambda k: 0.01,_flush_text_debounce_now=lambda k: _asyncio.sleep(0),_flush_text_debounce=lambda k,d: _asyncio.sleep(0))
            await mod.BasePlatformAdapter._queue_text_debounce(_self,'sess1',_types.SimpleNamespace())
            for _st in list(_store.values()):
                if getattr(_st,'task',None) is not None: _st.task.cancel()
            return 'done'
        return _asyncio.run(_main())

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
