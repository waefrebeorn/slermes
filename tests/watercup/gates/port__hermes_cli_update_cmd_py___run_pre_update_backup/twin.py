'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd_maint.py'
    PY_FN='_run_pre_update_backup'
    C_FN='cc809_run_pre_update_backup_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _g=mod._run_pre_update_backup.__globals__
        _old=_g.get('_resolve_pre_update_backup_mode'); _g['_resolve_pre_update_backup_mode']=lambda args: 'off'
        try:
            _r=mod._run_pre_update_backup(_types.SimpleNamespace(no_backup=False))
            return 'None' if _r is None else str(_r)
        finally: _g['_resolve_pre_update_backup_mode']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
