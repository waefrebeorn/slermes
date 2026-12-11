'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='start_gateway'
    C_FN='cc1020_start_gateway_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, sys as _sys, asyncio as _aio
        async def _boot(*a,**k): return True
        _fake=_types.ModuleType('gateway.run_bootstrap'); _fake.start_gateway=_boot
        _saved=_sys.modules.get('gateway.run_bootstrap'); _sys.modules['gateway.run_bootstrap']=_fake
        try:
            _r=_aio.run(mod.start_gateway())
            return str(_r)
        finally:
            if _saved is None: _sys.modules.pop('gateway.run_bootstrap',None)
            else: _sys.modules['gateway.run_bootstrap']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
