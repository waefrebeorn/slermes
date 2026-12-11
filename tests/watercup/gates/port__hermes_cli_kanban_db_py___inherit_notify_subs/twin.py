'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/kanban_db.py'
    PY_FN='_inherit_notify_subs'
    C_FN='cc573_inherit_notify_subs_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        class _Conn:
            def execute(self,sql,params=()): raise AssertionError('unused')
        mod._inherit_notify_subs(_Conn(),'child1',list(fx.get('parents') or []))
        return 'done'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
