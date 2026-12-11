'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='run_gateway'
    C_FN='cc627_run_gateway_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _fake=_types.ModuleType('hermes_cli.gateway_windows_unelevated')
        def _exit(diag): raise SystemExit(int(fx.get('code') or 0))
        _fake.exit_if_handed_to_shell=_exit
        _saved=_sys.modules.get('hermes_cli.gateway_windows_unelevated'); _sys.modules['hermes_cli.gateway_windows_unelevated']=_fake
        _g=mod.run_gateway.__globals__
        _saved2=_g.get('_make_exit_diag'); _g['_make_exit_diag']=lambda: None
        try:
            mod.run_gateway()
            return 'done'
        except SystemExit as _e:
            return f'exit:{_e.code}'
        finally:
            if _saved2 is not None: _g['_make_exit_diag']=_saved2
            if _saved is None: _sys.modules.pop('hermes_cli.gateway_windows_unelevated',None)
            else: _sys.modules['hermes_cli.gateway_windows_unelevated']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
