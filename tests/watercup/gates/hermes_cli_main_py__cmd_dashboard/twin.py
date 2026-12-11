'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='cmd_dashboard'
    C_FN='cc633_cmd_dashboard_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _g=mod.cmd_dashboard.__globals__
        _saved=_g.get('_dashboard_lifecycle_flags')
        def _raise(args,token): raise SystemExit(int(fx.get('code') or 0))
        _g['_dashboard_lifecycle_flags']=_raise
        try:
            mod.cmd_dashboard(_types.SimpleNamespace(ssh_session_token_file=None))
            return 'done'
        except SystemExit as _e:
            return f'exit:{_e.code}'
        finally:
            if _saved is not None: _g['_dashboard_lifecycle_flags']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
