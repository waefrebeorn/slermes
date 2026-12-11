'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='BasePlatformAdapter._flush_text_debounce'
    C_FN='cc660_flush_text_debounce_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        async def _main():
            _self=_types.SimpleNamespace(_text_debounce_store=lambda: {})
            _t=_asyncio.ensure_future(mod.BasePlatformAdapter._flush_text_debounce(_self,'sess1',30.0))
            _t.cancel()
            try: await _t
            except _asyncio.CancelledError: pass
            return 'done'
        return _asyncio.run(_main())

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
