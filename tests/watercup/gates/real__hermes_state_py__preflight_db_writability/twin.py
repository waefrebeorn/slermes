'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_state.py'
    PY_FN='preflight_db_writability'
    C_FN='cc1080_preflight_db_writability_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import warnings as _w, pathlib as _pl
        _w.filterwarnings('ignore')
        _r=mod.preflight_db_writability(_pl.Path(':memory:'))
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
