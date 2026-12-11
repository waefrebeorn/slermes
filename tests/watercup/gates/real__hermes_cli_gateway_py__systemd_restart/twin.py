'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='systemd_restart'
    C_FN='cc624_systemd_restart_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod.systemd_restart.__globals__
        _saved=_g.get('_systemd_scope_preamble')
        def _raise(action,system=False,preflight_user=False,**kw): raise SystemExit(int(fx.get('code') or 0))
        _g['_systemd_scope_preamble']=_raise
        try:
            mod.systemd_restart()
            return 'done'
        except SystemExit as _e:
            return f'exit:{_e.code}'
        finally:
            if _saved is not None: _g['_systemd_scope_preamble']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
