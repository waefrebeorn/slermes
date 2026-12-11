'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='cmd_model'
    C_FN='cc646_cmd_model_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _g=mod.cmd_model.__globals__
        _saved=_g.get('_require_tty')
        def _raise(what): raise SystemExit(int(fx.get('code') or 0))
        _g['_require_tty']=_raise
        try:
            mod.cmd_model(_types.SimpleNamespace(refresh=False))
            return 'done'
        except SystemExit as _e:
            return f'exit:{_e.code}'
        finally:
            if _saved is not None: _g['_require_tty']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
