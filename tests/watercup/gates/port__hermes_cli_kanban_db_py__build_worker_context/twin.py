'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/kanban_db.py'
    PY_FN='build_worker_context'
    C_FN='cc588_build_worker_context_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod.build_worker_context.__globals__
        _o1=_g.get('get_task')
        if _o1 is not None: _g['get_task']=lambda conn,task_id: object() if fx.get('has_task') else None
        class _Conn: pass
        try:
            return mod.build_worker_context(_Conn(),'t1')
        except ValueError:
            return 'raised:ValueError'
        finally:
            if _o1 is not None: _g['get_task']=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
