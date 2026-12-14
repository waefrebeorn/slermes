'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd_windows.py'
    PY_FN='_wait_for_windows_update_gateway_exit'
    C_FN='cc570_wait_gateway_exit_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _r=mod._wait_for_windows_update_gateway_exit(list(fx.get('pids') or []),timeout=1.0)
        return '{'+', '.join(repr(x) for x in sorted(_r))+'}' if _r else 'set()'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
