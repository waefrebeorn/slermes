'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/kanban.py'
    PY_FN='_check_dispatcher_presence'
    C_FN='cc1106_check_dispatcher_presence_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl, warnings as _w
        _w.filterwarnings('ignore')
        _r=mod._check_dispatcher_presence(_pl.Path('C:/Users/eman5/AppData/Local/hermes/cache/scratch/nope_home'))
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
