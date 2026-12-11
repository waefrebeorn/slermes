'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway_windows.py'
    PY_FN='_assert_windows'
    C_FN='cc453_assert_windows_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys
        _saved=_sys.platform; _sys.platform='win32' if fx.get('is_win32') else 'linux'
        try:
            mod._assert_windows(); return 'None'
        except RuntimeError as _e: return f"RAISED:{_e}"
        finally: _sys.platform=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
