'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='cmd_version'
    C_FN='cc649_cmd_version_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _g=mod.cmd_version.__globals__
        _saved=_g.get('_print_version_info'); _g['_print_version_info']=lambda check_updates=False: None
        try:
            mod.cmd_version(_types.SimpleNamespace())
            return 'done'
        finally:
            if _saved is not None: _g['_print_version_info']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
