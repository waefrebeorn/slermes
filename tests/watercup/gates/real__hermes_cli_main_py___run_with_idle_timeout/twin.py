'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='_run_with_idle_timeout'
    C_FN='cc645_run_with_idle_timeout_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        _g=mod._run_with_idle_timeout.__globals__
        _saved=_g.get('stop_historical_updater')
        def _raise(name): raise SystemExit(int(fx.get('code') or 0))
        _g['stop_historical_updater']=_raise
        try:
            mod._run_with_idle_timeout(['x'],_pl.PurePosixPath('/r'))
            return 'done'
        except SystemExit as _e:
            return f'exit:{_e.code}'
        finally:
            if _saved is not None: _g['stop_historical_updater']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
