'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd_windows.py'
    PY_FN='_venv_launcher_ancestors'
    C_FN='cc801_venv_launcher_ancestors_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _oldm=mod._m; mod._m=lambda: _types.SimpleNamespace(_is_windows=lambda: False)
        _gmod=mod._venv_launcher_ancestors.__globals__
        _oldp=_gmod.get('_psutil'); _gmod['_psutil']=lambda: object()
        try:
            _r=mod._venv_launcher_ancestors([1])
            return str(_r)
        finally:
            mod._m=_oldm; _gmod['_psutil']=_oldp

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
