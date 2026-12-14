'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd_windows.py'
    PY_FN='_pause_windows_gateways_for_update'
    C_FN='cc803_pause_windows_gateways_for_update_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _oldm=mod._m; mod._m=lambda: _types.SimpleNamespace(_is_windows=lambda: False)
        try:
            _r=mod._pause_windows_gateways_for_update()
            return 'None' if _r is None else str(_r)
        finally: mod._m=_oldm

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
