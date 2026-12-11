'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/kanban_db.py'
    PY_FN='known_assignees'
    C_FN='cc443_known_assignees_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import json as _j
        _o1=getattr(mod,'list_profiles_on_disk',None)
        if _o1 is not None: mod.list_profiles_on_disk=lambda: list(fx.get('on_disk') or [])
        _o2=getattr(mod,'_counts_by_assignee',None)
        if _o2 is not None: mod._counts_by_assignee=lambda conn: dict(fx.get('counts') or {})
        try: return _j.dumps(mod.known_assignees(object()),sort_keys=True)
        finally:
            if _o1 is not None: mod.list_profiles_on_disk=_o1
            if _o2 is not None: mod._counts_by_assignee=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
