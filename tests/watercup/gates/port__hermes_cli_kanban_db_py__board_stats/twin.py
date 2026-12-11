'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/kanban_db.py'
    PY_FN='board_stats'
    C_FN='cc578_board_stats_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        class _Row:
            def __getitem__(self,key): return None
        class _Cur:
            def __iter__(self): return iter([])
            def fetchone(self): return _Row()
        class _Conn:
            def execute(self,sql,params=()): return _Cur()
        _g=mod.board_stats.__globals__
        _o1=_g.get('_counts_by_assignee')
        if _o1 is not None: _g['_counts_by_assignee']=lambda conn: {}
        try:
            _d=mod.board_stats(_Conn())
            return f"{_d['by_status']}|{_d['by_assignee']}|{_d['oldest_ready_age_seconds']}"
        finally:
            if _o1 is not None: _g['_counts_by_assignee']=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
