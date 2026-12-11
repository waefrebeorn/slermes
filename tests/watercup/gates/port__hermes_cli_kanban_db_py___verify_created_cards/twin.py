'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/kanban_db.py'
    PY_FN='_verify_created_cards'
    C_FN='cc573_verify_created_cards_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        class _Conn:
            def execute(self,sql,params=()): raise AssertionError('unused')
        _r=mod._verify_created_cards(_Conn(),'t1',list(fx.get('claimed') or []))
        return f"({list(_r[0])}, {list(_r[1])})"

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
