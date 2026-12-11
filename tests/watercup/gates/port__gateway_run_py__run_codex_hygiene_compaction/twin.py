'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='run_codex_hygiene_compaction'
    C_FN='cc997_run_codex_hygiene_compaction_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import asyncio as _aio
        _r=_aio.run(mod.run_codex_hygiene_compaction(object(),'sk1','sid1',auto_mode='off',history=[],approx_tokens=0,timeout_seconds=1.0))
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
