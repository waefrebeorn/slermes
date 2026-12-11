'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/kanban_db.py'
    PY_FN='_end_run'
    C_FN='cc574_end_run_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._end_run.__globals__
        _o1=_g.get('_current_run_id')
        if _o1 is not None: _g['_current_run_id']=lambda conn,task_id: fx.get('run_id')
        class _Conn:
            def execute(self,sql,params=()): raise AssertionError('unused')
        try:
            _r=mod._end_run(_Conn(),'t1',outcome='done')
            return str(_r) if _r is not None else 'None'
        finally:
            if _o1 is not None: _g['_current_run_id']=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
