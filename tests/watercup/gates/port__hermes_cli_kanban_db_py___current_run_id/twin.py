'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/kanban_db.py'
    PY_FN='_current_run_id'
    C_FN='cc572_current_run_id_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        class _Row:
            def __getitem__(self,key): return fx.get('row_val')
        class _Cur:
            def fetchone(self): return _Row() if fx.get('row_val') is not None else None
        class _Conn:
            def execute(self,sql,params): return _Cur()
        _r=mod._current_run_id(_Conn(),'t1')
        return str(_r) if _r is not None else 'None'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
