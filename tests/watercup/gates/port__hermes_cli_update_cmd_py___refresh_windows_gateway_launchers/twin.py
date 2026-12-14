'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd_windows.py'
    PY_FN='_refresh_windows_gateway_launchers'
    C_FN='cc794_refresh_windows_gateway_launchers_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _g=mod._refresh_windows_gateway_launchers.__globals__
        _old=_g.get('_m')
        _g['_m']=lambda: _types.SimpleNamespace(_is_windows=lambda: False)
        try:
            mod._refresh_windows_gateway_launchers()
            return 'done'
        finally: _g['_m']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
