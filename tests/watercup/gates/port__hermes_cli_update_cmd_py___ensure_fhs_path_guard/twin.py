'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd_maint.py'
    PY_FN='_ensure_fhs_path_guard'
    C_FN='cc792_ensure_fhs_path_guard_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, sys as _sys
        _g=mod._ensure_fhs_path_guard.__globals__
        _old=_g.get('_m')
        _g['_m']=lambda: _types.SimpleNamespace(sys=_types.SimpleNamespace(platform='win32'))
        try:
            mod._ensure_fhs_path_guard()
            return 'done'
        finally: _g['_m']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
