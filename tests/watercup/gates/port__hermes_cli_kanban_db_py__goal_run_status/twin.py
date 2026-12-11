'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/kanban_db.py'
    PY_FN='goal_run_status'
    C_FN='cc464_goal_run_status_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _o1=getattr(mod,'get_task',None)
        if _o1 is not None:
            mod.get_task=lambda conn,tid: None if fx.get('task_none') else _types.SimpleNamespace(status=fx.get('task_status') or '',current_run_id=fx.get('current_run_id'))
        _o2=getattr(mod,'_RUN_OUTCOME_TERMINAL_STATUS',None)
        mod._RUN_OUTCOME_TERMINAL_STATUS={fx.get('outcome'): fx.get('terminal')} if fx.get('outcome') else {}
        class _Cur:
            def __init__(self,row): self._row=row
            def fetchone(self): return self._row
        class _Conn:
            def execute(self,sql,params=()):
                if 'task_runs' in sql: return _Cur({'outcome': fx.get('outcome')} if fx.get('expected_run_id') is not None else None)
                return _Cur({'kind': fx.get('event_kind')} if fx.get('event_kind') else None)
        try:
            _r=mod.goal_run_status(_Conn(),'t_1',fx.get('expected_run_id'))
            return _r if _r is not None else 'None'
        finally:
            if _o1 is not None: mod.get_task=_o1
            if _o2 is not None: mod._RUN_OUTCOME_TERMINAL_STATUS=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
