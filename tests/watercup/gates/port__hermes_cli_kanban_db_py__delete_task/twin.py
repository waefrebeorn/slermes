'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/kanban_db.py'
    PY_FN='delete_task'
    C_FN='cc582_delete_task_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import contextlib as _ctx
        _g=mod.delete_task.__globals__
        _o1=_g.get('write_txn')
        if _o1 is not None: _g['write_txn']=lambda conn: _ctx.nullcontext()
        class _Cur:
            rowcount=int(fx.get('rowcount') or 0)
        class _Conn:
            def execute(self,sql,params=()): return _Cur()
        try: return str(mod.delete_task(_Conn(),'t1'))
        finally:
            if _o1 is not None: _g['write_txn']=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
