'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='_sweep_orphaned_runs'
    C_FN='cc697_sweep_orphaned_runs_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        async def _sweep(s): return None
        _old=getattr(mod,'_api_runs',None)
        mod._api_runs=_types.SimpleNamespace(_sweep_orphaned_runs=_sweep)
        try:
            _asyncio.run(mod.APIServerAdapter._sweep_orphaned_runs(_types.SimpleNamespace()))
            return 'done'
        finally: mod._api_runs=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
