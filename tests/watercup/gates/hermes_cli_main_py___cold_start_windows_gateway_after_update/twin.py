'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd_windows.py'
    PY_FN='_cold_start_windows_gateway_after_update'
    C_FN='cc570_cold_start_gateway_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _fake=_types.ModuleType('hermes_cli.update_cmd')
        class _MM:
            def _is_windows(self): return bool(fx.get('is_windows'))
        _fake._m=lambda: _MM()
        _fake._desktop_owns_gateway_lifecycle=lambda token=None: False
        _saved=_sys.modules.get('hermes_cli.update_cmd'); _sys.modules['hermes_cli.update_cmd']=_fake
        try: return str(mod._cold_start_windows_gateway_after_update())
        finally:
            if _saved is None: _sys.modules.pop('hermes_cli.update_cmd',None)
            else: _sys.modules['hermes_cli.update_cmd']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
