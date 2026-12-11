'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/kanban_db.py'
    PY_FN='child_ids'
    C_FN='cc576_child_ids_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod.child_ids.__globals__
        _o1=_g.get('_linked_ids')
        if _o1 is not None: _g['_linked_ids']=lambda conn,col,pcol,task_id: list(fx.get('ids') or [])
        class _Conn: pass
        try: return str(mod.child_ids(_Conn(),'t1'))
        finally:
            if _o1 is not None: _g['_linked_ids']=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
