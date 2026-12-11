'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/kanban_db.py'
    PY_FN='_synthesize_ended_run'
    C_FN='cc574_synthesize_ended_run_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        class _Row:
            def __getitem__(self,key): return {'assignee':'prof1','current_step_key':'step1'}.get(key)
        class _Cur:
            def __init__(self,kind): self.kind=kind; self.lastrowid=int(fx.get('lastrowid') or 0)
            def fetchone(self): return _Row()
        class _Conn:
            def execute(self,sql,params=()):
                return _Cur('insert' if 'INSERT' in sql else 'select')
        return str(mod._synthesize_ended_run(_Conn(),'t1',outcome='done'))

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
