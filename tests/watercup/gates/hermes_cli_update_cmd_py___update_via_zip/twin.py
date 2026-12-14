'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd_zip.py'
    PY_FN='_update_via_zip'
    C_FN='cc808_update_via_zip_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, sys as _sys
        def _exit(code):
            raise SystemExit(code)
        _oldm=mod._m; mod._m=lambda: _types.SimpleNamespace(_resolve_update_branch=lambda a: 'dev',sys=_types.SimpleNamespace(exit=_exit))
        _g=mod._update_via_zip.__globals__
        _oldr=_g.get('_record_stop'); _g['_record_stop']=lambda *a,**k: None
        try:
            mod._update_via_zip(_types.SimpleNamespace())
            return 'noexit'
        except SystemExit as _e:
            return f'exit:{_e.code}'
        finally:
            mod._m=_oldm; _g['_record_stop']=_oldr

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
