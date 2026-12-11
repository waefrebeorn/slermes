'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/kanban_db.py'
    PY_FN='_reclaim_dangling_run'
    C_FN='cc575_reclaim_dangling_run_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        class _Row:
            def __getitem__(self,key): return fx.get('stale')
        class _Cur:
            def fetchone(self): return _Row() if fx.get('stale') is not None else None
        class _Conn:
            def execute(self,sql,params=()): return _Cur()
        mod._reclaim_dangling_run(_Conn(),'t1',statuses=('done',),now=100,note='n')
        return 'done'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
