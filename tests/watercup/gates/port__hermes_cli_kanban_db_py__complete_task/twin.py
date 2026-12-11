'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/kanban_db.py'
    PY_FN='complete_task'
    C_FN='cc583_complete_task_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod.complete_task.__globals__
        _o1=_g.get('_parents_satisfied')
        if _o1 is not None: _g['_parents_satisfied']=lambda conn,task_id: bool(fx.get('parents_ok'))
        class _Conn: pass
        try: return str(mod.complete_task(_Conn(),'t1',result='done'))
        finally:
            if _o1 is not None: _g['_parents_satisfied']=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
